#import "BloomWire.h"
#import "WallpaperProtocol.h"
#import "Renderer.h"
#import "Playback.hpp"
#import "Catalog.hpp"
#include "Density.hpp"
#include "Scroll.hpp"
#import <QuartzCore/QuartzCore.h>
#import <IOSurface/IOSurface.h>
#import <objc/runtime.h>
#import <os/log.h>
#include <dlfcn.h>
#import <Security/Security.h>
#import <bsm/libbsm.h>
@interface NSXPCConnection (BloomPeer)
@property(readonly) audit_token_t auditToken;
@end

// ExtensionFoundation provides a proxied connection. Validate its peer by
// audit token before exposing anything, without mutating the system proxy.
static BOOL isWallpaperHost(NSXPCConnection *c) {
    if(![c respondsToSelector:@selector(auditToken)]) return NO;
    audit_token_t token=c.auditToken;
    NSDictionary *spec=@{(__bridge NSString *)kSecGuestAttributeAudit:[NSData dataWithBytes:&token length:sizeof(token)]};
    SecCodeRef code=nullptr; SecRequirementRef requirement=nullptr;
    OSStatus status=SecCodeCopyGuestWithAttributes(nullptr,(__bridge CFDictionaryRef)spec,kSecCSDefaultFlags,&code);
    if(!status) status=SecRequirementCreateWithString(CFSTR("anchor apple and identifier \"com.apple.wallpaper.agent\""),kSecCSDefaultFlags,&requirement);
    if(!status) status=SecCodeCheckValidity(code,kSecCSDefaultFlags,requirement);
    if(code) CFRelease(code);
    if(requirement) CFRelease(requirement);
    return status==errSecSuccess;
}

// Private system integration is confined to this executable. The app and its
// desktop renderer never load WallpaperExtensionKit or require private APIs.
@interface NSObject (BloomHostContext)
+ (id)remoteContextWithOptions:(NSDictionary *)options;
- (unsigned int)contextId;
- (void)setLayer:(CALayer *)layer;
@end

NSArray<NSDictionary<NSString *,NSString *> *> *BloomScenes() {
    NSMutableArray *scenes=[NSMutableArray array];
    for(const auto &spec:catalog) if(spec.poster)
        [scenes addObject:@{@"id":@(spec.id),@"title":@(spec.title),@"poster":@(spec.poster)}];
    return scenes;
}
static os_log_t journal;
static BOOL available;
static NSError *unavailable() {
    return [NSError errorWithDomain:@"local.asciibloom.wallpaper.orbit" code:1
        userInfo:@{NSLocalizedDescriptionKey:@"Wallpaper service unavailable"}];
}

// These two private wrappers have exactly one stored value on the supported
// OS. Do not guess offsets or construct an instance if its layout changed.
static ptrdiff_t field(Class c,const char *name) {
    if(!c || class_getInstanceSize(c)!=16) return -1;
    unsigned count=0;
    Ivar *vars=class_copyIvarList(c,&count);
    bool ok=count==1 && !strcmp(ivar_getName(vars[0]),name) && ivar_getOffset(vars[0])==8;
    free(vars); return ok?8:-1;
}
static id box(NSString *name,const char *ivar,const void *value,size_t size) {
    Class cls=NSClassFromString(name);
    ptrdiff_t offset=field(cls,ivar);
    if(offset<0 || size>sizeof(uint64_t)) return nil;
    id obj=class_createInstance(cls,0);
    if(obj) memcpy(static_cast<char *>((__bridge void *)obj)+offset,value,size);
    return obj;
}
BOOL BloomLoad() {
    static dispatch_once_t once;
    dispatch_once(&once,^{
        journal=os_log_create("local.asciibloom.wallpaper","provider");
        int major=(int)NSProcessInfo.processInfo.operatingSystemVersion.majorVersion;
        if(major!=27 && major!=26) return;
        if(!dlopen("/System/Library/PrivateFrameworks/WallpaperExtensionKit.framework/WallpaperExtensionKit",RTLD_LOCAL|RTLD_LAZY)) return;
        available=field(NSClassFromString(@"WallpaperRemoteContextXPC"),"box")>=0 &&
                  field(NSClassFromString(@"WallpaperSnapshotXPC"),"rawValue")>=0 &&
                  [NSClassFromString(@"CAContext") respondsToSelector:@selector(remoteContextWithOptions:)];
        os_log(journal,"provider loaded, compatible=%d",available);
    });
    return available;
}

static NSString *const prefsNote=@"local.asciibloom.wallpaper.transport";
static NSMutableDictionary *slots, *bindings;
static BOOL asleep,locked,paused,hideInkButterfly;
static float light=1;
static Density densities;
static int wavePercent=defaultWavePercent, dragonPanel=defaultDragon;
static Playback transport;
static ink::Session inkSession;
// Only the system surface drives the flight. Remote snapshots and a fresh
// layer after lock/unlock share the same timeline. Picker previews are inert.
static ninth::Passage visitor;
static lens::Flight orbitFlight;
static double renderSpeed=1;
static double lastNotice=-100;
static bool notified=false;
static void notifyFlight(bool lock,double now){
    if(inkSession.locked()!=lock){
        inkSession.present(lock,now);
        os_log(journal,"Ink lock=%d pending=%d phase=%d",lock,inkSession.pending(),int(inkSession.state()));
    }
    orbitFlight.present(lock,now);
    if(visitor.locked()==lock)return;
    visitor.present(lock?Stage::Locked:Stage::Desktop,now);
    os_log(journal,"Starry transition lock=%d",lock);
}
static NSTimer *ticker;
static BOOL observations;
static const double interval=1./24;

@interface OrbitSurface : NSObject
@property(nonatomic,strong) id context;
@property(nonatomic,strong) CAMetalLayer *layer;
@property(nonatomic,strong) Renderer *renderer;
@property(nonatomic,copy) NSString *key, *token;
@property(nonatomic,assign) BOOL preview,suspended;
@property(nonatomic,assign) CFTimeInterval expires;
@property(nonatomic,copy) NSString *mode;
- (instancetype)initWithRequest:(NSDictionary *)info;
- (void)apply:(NSDictionary *)info;
- (void)draw;
- (void)drawOnTick:(double)now;
- (id)snapshot;
- (id)remote;
@end
@implementation OrbitSurface {
    const SceneSpec *_scene;
    Playback _mood;
    ninth::Cadence _cadence;
    double _last;
    CGDirectDisplayID _display;
    Mode _drawnScene;
}
- (instancetype)initWithRequest:(NSDictionary *)info {
    if(!(self=[super init])) return nil;
    _scene=&catalog[0];
    _preview=[info[@"preview"] boolValue];
    NSNumber *display=info[@"display"];
    _display=display.unsignedIntValue;
    CGFloat w=[info[@"width"] doubleValue],h=[info[@"height"] doubleValue];
    CGFloat scale=[info[@"scale"] doubleValue];
    if(!(w>=64 && w<=16384 && h>=48 && h<=16384 && w/h>=.3 && w/h<=6)) { w=1920;h=1080; }
    if(!(scale>=.5 && scale<=4)) scale=1;
    CGSize extent=CGSizeMake(w,h);
    if(!_preview && display.unsignedIntValue) {
        CGRect bounds=CGDisplayBounds(display.unsignedIntValue);
        if(bounds.size.width>0 && bounds.size.height>0 && fabs(w/scale-bounds.size.width)<2 &&
            fabs(h/scale-bounds.size.height)<2) extent=bounds.size;
    }
    CGFloat factor=std::min(scale,(_preview?1280.:7680.)/std::max(extent.width,extent.height));
    factor=std::min(factor,sqrt(34000000./(extent.width*extent.height)));
    CGSize pixels=CGSizeMake(round(extent.width*factor),round(extent.height*factor));
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    NSString *path=[NSBundle.mainBundle pathForResource:@"Ink" ofType:@"metal"];
    if(!device || !path) return nil;
    _renderer=[[Renderer alloc] initWithDevice:device shader:path];
    if(!_renderer) return nil;
    _context=[NSClassFromString(@"CAContext") remoteContextWithOptions:display?@{@"displayId":display}:@{}];
    if(![_context respondsToSelector:@selector(contextId)] || ![_context contextId]) return nil;
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    _layer=[CAMetalLayer layer]; _layer.device=device; _layer.opaque=YES;
    _layer.pixelFormat=MTLPixelFormatBGRA8Unorm;
    _layer.frame=CGRectMake(0,0,extent.width,extent.height);
    _layer.contentsScale=factor; _layer.drawableSize=pixels;
    _layer.backgroundColor=[NSColor colorWithSRGBRed:34/255. green:33/255. blue:31/255. alpha:1].CGColor;
    [_context setLayer:_layer]; [CATransaction commit]; [CATransaction flush];
    _mode=@"default";
    os_log(journal,"surface created preview=%d pixels=%dx%d",_preview,(int)pixels.width,(int)pixels.height);
    return self;
}
- (void)apply:(NSDictionary *)info {
    if(info[@"scene"]) for(const auto &spec:catalog) {
        if(spec.poster && [info[@"scene"] isEqual:@(spec.id)]) {
            if(_scene!=&spec) os_log(journal,"scene=%{public}s preview=%d",spec.id,_preview);
            _scene=&spec;
        }
    }
    if(info[@"presentationMode"]) _mode=info[@"presentationMode"];
    if(info[@"activityState"]) _suspended=[info[@"activityState"] isEqual:@"suspended"];
    Stage stage=Stage::Desktop;
    if(!_preview) {
        if([_mode isEqual:@"idle"]) stage=Stage::Idle;
        else if([_mode isEqual:@"locked"] || locked) stage=Stage::Locked;
    }
    double now=CACurrentMediaTime();
    _mood.present(stage,now);
    if(!_preview && !_suspended && (_scene->mode==Mode::Starry || _scene->mode==Mode::BlackHole || _scene->mode==Mode::Inkwell) && now-lastNotice>1.0 && info[@"presentationMode"]){
        if([_mode isEqual:@"locked"])notifyFlight(true,now);
        else if([_mode isEqual:@"default"] && !(notified&&locked))notifyFlight(false,now);
    }
    if(_mood.activity(_suspended,!_preview && (stage==Stage::Locked || locked),now)){
        _cadence.wake(now);
        orbitFlight.wake(now);
        os_log(journal,"resuming on lock screen, wake envelope armed");
    }
}
- (id)remote {
    uint32_t value=[_context contextId];
    return box(@"WallpaperRemoteContextXPC","box",&value,sizeof(value));
}
- (FrameSample)sample {
    double now=CACurrentMediaTime();
    [_renderer setDensity:densities.get(_scene->mode) forMode:_scene->mode]; _renderer.wavePercent=wavePercent;
    _renderer.dragonPanel=dragonPanel;
    auto frame=transport.frame(now,_scene->period);
    if(_scene->mode==Mode::Inkwell){
        auto f=_preview?ink::Frame{84,0,0,0}:inkSession.frame(now);
        frame.seconds=f.pen;
        _renderer.inkFrame=f;
        _renderer.hideInkButterfly=hideInkButterfly;
    }
    if(_scene->mode==Mode::Starry){
        auto event=_preview?ninth::Phase{}:visitor.frame(now);
        event.skyRate=renderSpeed;
        _renderer.visitor=event;
        if(_renderer.draws==0 || _renderer.draws==48)
            os_log(journal,"Starry preview=%d trip=%.3f returning=%d",_preview,event.trip,event.returning);
    }
    frame.look=_mood.frame(now).look;
    if(!_preview && _scene->mode==Mode::BlackHole)frame.look.trip=orbitFlight.frame(now);
    return frame;
}
- (void)wake {
    double now=CACurrentMediaTime();
    _mood.wake(now);
    if(!_preview)orbitFlight.wake(now);
    _cadence.wake(now);
}
- (void)drawOnTick:(double)now {
    bool desktop=!_preview && !locked && [_mode isEqual:@"default"];
    if(_cadence.due(now,_scene->mode,renderSpeed,desktop,visitor))[self draw];
}
- (void)draw {
    if(asleep || (_preview && _last>0 && CACurrentMediaTime()-_last<.1)) return;
    auto frame=[self sample];
    id<CAMetalDrawable> drawable=[_layer nextDrawable];
    _renderer.atmosphere=frame.look;
    if(drawable && [_renderer renderTo:drawable.texture drawable:drawable time:frame.seconds mode:_scene->mode brightness:light]) {
        _last=CACurrentMediaTime();
        _drawnScene=_scene->mode;
        if(_renderer.draws==1 || _renderer.draws==48) os_log(journal,"presented %{public}lu frames preview=%d scene=%{public}s",(unsigned long)_renderer.draws,_preview,_scene->id);
    }
}
// A preview or a discarded layer must never suppress the desktop player.
- (void)reportDesktop {
    if(_preview || _suspended || _expires>0 || !_last || _drawnScene!=_scene->mode ||
       ![_mode isEqual:@"default"] || (!paused && CACurrentMediaTime()-_last>1.5)) return;
    NSString *status=[NSString stringWithFormat:@"%u,%d,%.6f",_display,int(_drawnScene),CACurrentMediaTime()];
    [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"local.asciibloom.wallpaper.live"
        object:status userInfo:nil deliverImmediately:YES];
}
- (id)snapshot {
    // Render from the same scene and clock, never from the user's desktop.
    CGSize px=_layer.drawableSize;
    size_t w=px.width,h=px.height;
    NSDictionary *properties=@{(id)kIOSurfaceWidth:@(w),(id)kIOSurfaceHeight:@(h),
      (id)kIOSurfaceBytesPerElement:@4,(id)kIOSurfacePixelFormat:@(0x42475241)};
    IOSurfaceRef buffer=IOSurfaceCreate((__bridge CFDictionaryRef)properties);
    if(!buffer) return nil;
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];
    desc.usage=MTLTextureUsageRenderTarget; desc.storageMode=MTLStorageModeShared;
    id<MTLTexture> out=[_layer.device newTextureWithDescriptor:desc iosurface:buffer plane:0];
    auto frame=[self sample]; _renderer.atmosphere=frame.look;
    id result=nil;
    if(out && [_renderer renderTo:out drawable:nil time:frame.seconds mode:_scene->mode brightness:light])
        result=box(@"WallpaperSnapshotXPC","rawValue",&buffer,sizeof(buffer));
    // The wrapper owns the +1 reference on success.
    if(!result) CFRelease(buffer);
    return result;
}
@end

static void reschedule() {
    BOOL needed=NO;
    for(OrbitSurface *s in slots.allValues) if(!s.suspended) needed=YES;
    if(!needed || asleep || paused) { [ticker invalidate]; ticker=nil; return; }
    if(ticker) return;
    ticker=[NSTimer timerWithTimeInterval:interval repeats:YES block:^(NSTimer *){
        @autoreleasepool {
            double now=CACurrentMediaTime();
            for(OrbitSurface *s in slots.allValues) if(!s.suspended) [s drawOnTick:now];
        }
    }];
    ticker.tolerance=.003;
    [NSRunLoop.mainRunLoop addTimer:ticker forMode:NSRunLoopCommonModes];
}
static void beginObserving() {
    if(observations) return;
    NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
    // A new lock-screen host may start before the controller replies.
    // Keep the last playing speed, never a temporary pause.
    NSInteger cols=[defaults integerForKey:@"inkColumns"];
    NSInteger packed=[defaults integerForKey:@"sceneDensities"];
    if([defaults objectForKey:@"sceneDensities"] && packed>=0 && packed<Density::limit)densities.bits=unsigned(packed);
    else if(cols==576||cols==720||cols==864||cols==1008)densities.set(Mode::Inkwell,int(cols-576)/144);
    double saved=[defaults doubleForKey:@"playbackRate"];
    if(saved==.5 || saved==1 || saved==1.5){
        renderSpeed=saved;
        transport.rate(CACurrentMediaTime(),saved);
    }
    if([defaults objectForKey:@"wavePercent"])
        wavePercent=std::clamp<int>(int([defaults integerForKey:@"wavePercent"]),0,100);
    dragonPanel=scroll::select(int([defaults integerForKey:@"dragonPanel"]));
    hideInkButterfly=[defaults boolForKey:@"hideInkButterfly"];
    inkSession.speed(CACurrentMediaTime(),renderSpeed);
    observations=YES; slots=[NSMutableDictionary dictionary]; bindings=[NSMutableDictionary dictionary];
    NSOperationQueue *main=NSOperationQueue.mainQueue;
    NSNotificationCenter *ws=NSWorkspace.sharedWorkspace.notificationCenter;
    [ws addObserverForName:NSWorkspaceScreensDidSleepNotification object:nil queue:main usingBlock:^(NSNotification *){
        asleep=YES; reschedule(); os_log(journal,"display sleep");
    }];
    [ws addObserverForName:NSWorkspaceScreensDidWakeNotification object:nil queue:main usingBlock:^(NSNotification *){
        asleep=NO;
        for(OrbitSurface *s in slots.allValues) { [s wake]; [s draw]; }
        reschedule(); os_log(journal,"display wake");
    }];
    NSDistributedNotificationCenter *dc=NSDistributedNotificationCenter.defaultCenter;
    for(NSString *event in @[@"com.apple.screenIsLocked",@"com.apple.screenIsUnlocked"]) {
        [dc addObserverForName:event object:nil queue:main usingBlock:^(NSNotification *n){
            locked=[n.name isEqual:@"com.apple.screenIsLocked"];
            lastNotice=CACurrentMediaTime();
            notified=true;
            notifyFlight(locked,lastNotice);
            for(OrbitSurface *s in slots.allValues) [s apply:@{}];
            os_log(journal,"lock notification=%d",locked);
        }];
    }
    [dc addObserverForName:@"local.asciibloom.wallpaper.probe" object:nil queue:main usingBlock:^(NSNotification *){
        for(OrbitSurface *s in bindings.allValues) [s reportDesktop];
    }];
    [dc addObserverForName:prefsNote object:nil queue:main usingBlock:^(NSNotification *n){
        if(![n.object isKindOfClass:NSString.class] || [n.object length]>128) return;
        double base,anchor,rate,lum;int strength=defaultWavePercent,columns=densities.inkColumns(),hidden=0,chapter=dragonPanel;unsigned bits=densities.bits;
        int fields=sscanf([n.object UTF8String],"%lf,%lf,%lf,%lf,%d,%d,%u,%d,%d",&base,&anchor,&rate,&lum,&strength,&columns,&bits,&hidden,&chapter);
        if(fields<4 || (fields>=9 && scroll::select(chapter)!=chapter) || strength<0 || strength>100 || (fields>=8 && hidden!=0 && hidden!=1) ||
            !std::isfinite(base) || fabs(base)>1e10 || !std::isfinite(anchor) || fabs(anchor-CACurrentMediaTime())>10 ||
            !(rate==0 || rate==.5 || rate==1 || rate==1.5) || !(lum>=.5 && lum<=1.35)) return;
        BOOL butterflyChanged=fields>=8 && hideInkButterfly!=BOOL(hidden);
        transport.sync(base,anchor,rate);
        inkSession.speed(CACurrentMediaTime(),rate);
        if(rate==0&&fabs(base-78)<.001)inkSession.hold(CACurrentMediaTime());
        if(fields>=7 && bits<Density::limit)densities.bits=bits;
        else if(fields==6 && (columns==576||columns==720||columns==864||columns==1008))
            densities.set(Mode::Inkwell,(columns-576)/144);
        if([defaults integerForKey:@"sceneDensities"]!=densities.bits || ![defaults objectForKey:@"sceneDensities"])
            [defaults setInteger:densities.bits forKey:@"sceneDensities"];
        if(fields>=5 && strength!=wavePercent) {
            wavePercent=strength;
            [NSUserDefaults.standardUserDefaults setInteger:strength forKey:@"wavePercent"];
        }
        if(fields>=9 && chapter!=dragonPanel){
            dragonPanel=chapter;
            [defaults setInteger:dragonPanel forKey:@"dragonPanel"];
        }
        if(butterflyChanged) {
            hideInkButterfly=BOOL(hidden);
            [defaults setBool:hideInkButterfly forKey:@"hideInkButterfly"];
        }
        if(rate>0 && [defaults doubleForKey:@"playbackRate"]!=rate)
            [defaults setDouble:rate forKey:@"playbackRate"];
        light=lum; renderSpeed=rate; paused=rate==0;
        os_log(journal,"playback rate=%.2f, wave=%d, paused=%d",rate,wavePercent,paused);
        if(paused && fabs(base-waveKeySecond)<.001) os_log(journal,"reference shutter at 10 seconds");
        for(OrbitSurface *s in slots.allValues) if(!s.suspended) [s draw];
        reschedule();
    }];
    [dc postNotificationName:@"local.asciibloom.wallpaper.ready" object:nil];
}

typedef void (^Done)(NSError *);
typedef void (^Return)(id,NSError *);
typedef void (^Flag)(BOOL,NSError *);
@interface AgentConnection : NSObject <WallpaperExtensionXPCProtocol>
@property(nonatomic,copy) BloomReadRequest inspect;
@property(nonatomic,strong) id catalog;
@property(nonatomic,copy) NSString *fallback;
@end
@implementation AgentConnection
- (NSString *)keyFor:(id)token {
    return self.inspect(token,nil)[@"token"]?:_fallback;
}
- (void)provideSettingsViewModelsWithContentTypes:(id)types reply:(Return)reply {
    os_log(journal,"picker requested"); reply(_catalog,nil);
}
- (void)acquireWithId:(id)token request:(id)request reply:(Return)reply {
    NSDictionary *d=self.inspect(token,request);
    NSString *uid=d[@"token"]?:_fallback;
    dispatch_async(dispatch_get_main_queue(),^{
        beginObserving();
        BOOL preview=[d[@"preview"] boolValue];
        NSString *key=[NSString stringWithFormat:@"%d:%@:%gx%g@%g",preview,d[@"display"]?:@0,[d[@"width"] doubleValue],[d[@"height"] doubleValue],[d[@"scale"] doubleValue]];
        OrbitSurface *s=slots[key];
        if(!s && slots.count<12) s=[[OrbitSurface alloc] initWithRequest:d];
        id remote=[s remote];
        if(!remote) { reply(nil,unavailable()); return; }
        if(s.token && ![s.token isEqual:uid]) [bindings removeObjectForKey:s.token];
        s.token=uid; s.key=key; s.expires=0;
        if(!d[@"activityState"]) s.suspended=NO;
        slots[key]=s; bindings[uid]=s;
        [s apply:d]; [s draw]; [s reportDesktop];
        os_log(journal,"acquire preview=%d mode=%{public}@ suspended=%d",preview,s.mode,s.suspended);
        reply(remote,nil);
        reschedule();
    });
}
- (void)updateWithId:(id)token request:(id)request reply:(Done)reply {
    NSDictionary *d=self.inspect(token,request); NSString *uid=d[@"token"]?:_fallback;
    dispatch_async(dispatch_get_main_queue(),^{
        OrbitSurface *s=bindings[uid];
        if(s) {
            [s apply:d]; if(!s.suspended){ [s draw]; [s reportDesktop]; } reschedule();
            os_log(journal,"update mode=%{public}@ suspended=%d preview=%d",s.mode,s.suspended,s.preview);
        }
        reply(nil);
    });
}
- (void)invalidateWithId:(id)token reply:(Done)reply {
    NSString *uid=[self keyFor:token];
    dispatch_async(dispatch_get_main_queue(),^{
        OrbitSurface *s=bindings[uid];
        if(s) {
            [bindings removeObjectForKey:uid];
            // WallpaperAgent frequently drops and reacquires a layer during
            // lock/unlock. Preserve the actual last frame through that gap.
            s.expires=CACurrentMediaTime()+3;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,3100*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
                if(s.expires>0 && s.expires<=CACurrentMediaTime() && slots[s.key]==s) {
                    [slots removeObjectForKey:s.key]; reschedule();
                }
            });
        }
        reply(nil);
    });
}
- (void)snapshotWithId:(id)token reply:(Return)reply {
    NSString *uid=[self keyFor:token];
    dispatch_async(dispatch_get_main_queue(),^{
        id snapshot=[bindings[uid] snapshot]; reply(snapshot,snapshot?nil:unavailable());
    });
}
- (void)addChoiceRequestWithChoiceRequest:(id)r onBehalfOfProcess:(id)p reply:(Return)cb {cb(nil,unavailable());}
- (void)removeChoiceRequestWithChoiceRequest:(id)r reply:(Done)cb {cb(nil);}
- (void)selectedChoicesDidChangeFor:(id)t reply:(Done)cb {cb(nil);}
- (void)invokeContextMenuActionWithMenuItemID:(id)m groupItemID:(id)g reply:(Done)cb {cb(nil);}
- (void)isChoiceDownloadedWith:(id)c reply:(void (^)(NSNumber *,NSError *))cb {os_log(journal,"local asset available"); cb(@YES,nil);}
- (id)downloadWithChoiceID:(id)c reply:(Done)cb {cb(nil);return nil;}
- (void)pauseDownloadFor:(id)c reply:(Done)cb {cb(nil);}
- (void)cancelDownloadFor:(id)c reply:(Done)cb {cb(nil);}
- (void)resumeDownloadFor:(id)c reply:(Done)cb {cb(nil);}
- (void)removeDownloadFor:(id)c reply:(Done)cb {cb(nil);}
- (void)migrateSelectedChoiceFor:(id)t reply:(Return)cb {cb(nil,nil);}
- (void)migrateFrom:(id)from to:(id)to reply:(Done)cb {cb(nil);}
- (void)skipShuffledContentWithId:(id)t reply:(Done)cb {cb(nil);}
- (void)canSkipShuffledContentWithId:(id)t reply:(Flag)cb {cb(NO,nil);}
- (void)handleDebugRequestFor:(id)r reply:(Return)cb {cb(nil,nil);}
- (void)handleNotificationWithNamed:(id)n reply:(Done)cb {cb(nil);}
@end

static NSXPCInterface *serviceInterface() {
    NSMutableSet *types=[NSMutableSet setWithArray:@[NSString.class,NSNumber.class,NSData.class,NSArray.class,NSDictionary.class,NSURL.class,NSError.class]];
    for(NSString *name in @[@"WallpaperIDXPC",@"WallpaperCreationRequestXPC",@"WallpaperUpdateRequestXPC",
        @"WallpaperRemoteContextXPC",@"WallpaperSnapshotXPC",@"WallpaperContentTypeSetXPC",
        @"WallpaperSettingsViewModelsXPC",@"WallpaperChoiceIDXPC",@"WallpaperChoiceIDsXPC",
        @"WallpaperExtensionChoiceRequestXPC",@"WallpaperChoiceRequestAdditionResultXPC",
        @"WallpaperDebugRequestXPC",@"WallpaperDebugResponseXPC",@"WallpaperMigrationVersionXPC",@"AuditTokenXPC"]) {
        Class type=NSClassFromString(name);
        if(type) [types addObject:type];
    }
    Protocol *proto=@protocol(WallpaperExtensionXPCProtocol);
    NSXPCInterface *api=[NSXPCInterface interfaceWithProtocol:proto];
    unsigned count=0;
    auto descriptions=protocol_copyMethodDescriptionList(proto,YES,YES,&count);
    NSSet *objects=[NSSet setWithArray:@[NSStringFromSelector(@selector(acquireWithId:request:reply:)),
      NSStringFromSelector(@selector(isChoiceDownloadedWith:reply:)),
      NSStringFromSelector(@selector(snapshotWithId:reply:)),NSStringFromSelector(@selector(provideSettingsViewModelsWithContentTypes:reply:)),
      NSStringFromSelector(@selector(addChoiceRequestWithChoiceRequest:onBehalfOfProcess:reply:)),
      NSStringFromSelector(@selector(migrateSelectedChoiceFor:reply:)),NSStringFromSelector(@selector(handleDebugRequestFor:reply:))]];
    for(unsigned i=0;i<count;i++) {
        SEL selector=descriptions[i].name;
        NSMethodSignature *sig=[AgentConnection instanceMethodSignatureForSelector:selector];
        for(NSUInteger k=0;k+3<sig.numberOfArguments;k++)
            [api setClasses:types forSelector:selector argumentIndex:k ofReply:NO];
        if([objects containsObject:NSStringFromSelector(selector)])
            [api setClasses:types forSelector:selector argumentIndex:0 ofReply:YES];
    }
    free(descriptions);
    return api;
}
BOOL BloomAccept(NSXPCConnection *connection,id catalog,BloomReadRequest inspect) {
    if(!available || !catalog) return NO;
    // Only Apple system components should request wallpaper layers.
    if(!isWallpaperHost(connection)) { os_log_error(journal,"unverified wallpaper host"); return NO; }
    AgentConnection *session=[AgentConnection new];
    session.catalog=catalog; session.inspect=inspect; session.fallback=NSUUID.UUID.UUIDString;
    connection.exportedInterface=serviceInterface();
    connection.remoteObjectInterface=[NSXPCInterface interfaceWithProtocol:@protocol(WallpaperExtensionProxyXPCProtocol)];
    connection.exportedObject=session;
    [connection resume];
    // On an in-place update the system can retain yesterday's single entry
    // without asking the new provider for its catalog. Announce it once from
    // the verified connection, without editing the user's wallpaper store.
    static dispatch_once_t announce;
    dispatch_once(&announce,^{
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,750*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            id<WallpaperExtensionProxyXPCProtocol> proxy=[connection remoteObjectProxyWithErrorHandler:^(NSError *err){
                os_log_error(journal,"catalog handoff failed: %ld",(long)err.code);
            }];
            [proxy updateSettingsViewModels:catalog reply:^(NSError *err) {
                os_log(journal,"catalog handoff status=%ld, entries=%lu",(long)err.code,(unsigned long)BloomScenes().count);
            }];
        });
    });
    return YES;
}

int BloomProbe(id catalog) {
    if(!catalog || !available || !serviceInterface() || !BloomScenes().count) return 2;
    OrbitSurface *s=[[OrbitSurface alloc] initWithRequest:@{@"width":@960,@"height":@540,@"scale":@1}];
    if(!s.remote) return 3;
    [s apply:@{@"presentationMode":@"default",@"activityState":@"suspended"}];
    [s apply:@{@"presentationMode":@"locked",@"activityState":@"suspended"}];
    [s apply:@{@"presentationMode":@"locked",@"activityState":@"active"}];
    if(s.suspended) return 6;
    [s draw];
    id snap=[s snapshot];
    if(!snap) return 4;
    NSLog(@"context %@ snapshot %@, Metal draws=%lu",NSStringFromClass([s.remote class]),NSStringFromClass([snap class]),(unsigned long)s.renderer.draws);
    if(s.renderer.draws<2 || BloomScenes().count!=std::size(::catalog))return 5;
    [s apply:@{@"scene":@"kanagawa",@"presentationMode":@"idle"}];
    if(![s snapshot])return 7;
    [s apply:@{@"scene":@"starry",@"presentationMode":@"locked"}];
    if(![s snapshot] || !s.renderer.visitor.returning)return 9;
    auto now=CACurrentMediaTime();
    auto dark=visitor.frame(now+ninth::inbound+1);
    if(dark.trip!=0 || ninth::pose(dark).light!=0)return 10;
    visitor.present(Stage::Desktop,now+ninth::inbound+1);
    auto flight=visitor.frame(now+ninth::inbound+9);
    auto roost=visitor.frame(now+ninth::inbound+40);
    if(flight.returning || flight.trip<=0 || flight.trip>=1 || roost.trip!=1 || ninth::pose(roost).light!=1)return 11;
    NSLog(@"Lock, window extinction, unlock and cypress landing verified on provider clock");
    [s apply:@{@"scene":@"sunrise",@"presentationMode":@"locked"}];
    if(![s snapshot])return 12;
    [s apply:@{@"scene":@"sunrise",@"presentationMode":@"default"}];
    if(![s snapshot])return 13;
    [s apply:@{@"scene":@"inkwell",@"presentationMode":@"locked"}];
    if(![s snapshot])return 14;
    [s apply:@{@"scene":@"inkwell",@"presentationMode":@"default"}];
    if(![s snapshot])return 15;
    for(int k=1;k<=dragonCount;k++){
        dragonPanel=k;
        [s apply:@{@"scene":@"dragons",@"presentationMode":k%2?@"locked":@"default"}];
        if(![s snapshot] || s.renderer.dragonPanel!=k)return 16;
    }
    for(NSString *stage in @[@"idle",@"locked",@"default"]){
        [s apply:@{@"scene":@"crane",@"presentationMode":stage}];
        if(![s snapshot])return 17;
    }
    [s apply:@{@"scene":@"orbit",@"presentationMode":@"default"}];
    if(![s snapshot])return 8;
    NSLog(@"Seven picker entries and Orbit / Kanagawa / Starry / Sunrise / Inkwell / Dragons (9 chapters) / Crane / Orbit snapshot sequence OK");
    return 0;
}
