#import "BloomWire.h"
#import "WallpaperProtocol.h"
#import "Renderer.h"
#import "ConsoleState.h"
#import "PlaybackAnchor.h"
#import "NightMoments.h"
#import "Playback.hpp"
#import "Catalog.hpp"
#include "Density.hpp"
#include "Aquarium/GlassInput.hpp"
#include "Scroll.hpp"
#import <QuartzCore/QuartzCore.h>
#import <IOSurface/IOSurface.h>
#import <objc/runtime.h>
#import <os/log.h>
#include <dlfcn.h>
#include <limits>
#include <string>
#include <utility>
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
    for(auto mode:libraryOrder){
        const auto &spec=sceneSpec(mode);
        if(spec.poster)[scenes addObject:@{@"id":@(spec.id),@"title":@(spec.title),@"poster":@(spec.poster)}];
    }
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
static NightOffsets nightOffsets;
static int wavePercent=defaultWavePercent, dragonPanel=defaultDragon;
static Playback transport;
static AquaOptions aquariumOptions;
static AquaCue aquariumCue;
static aquarium::Plan studioPlan=aquarium::recommended(7);
static NSString *studioPlanWire;
static double studioPlanAnchor=-1;
static NSString *const aquariumOptionsKey=@"aquariumOptions";
static NSString *const brightnessKey=@"playbackBrightness";
static NSString *const studioPlanKey=@"studioPlanV1";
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
@property(nonatomic,readonly) Mode sceneMode;
- (instancetype)initWithRequest:(NSDictionary *)info;
- (void)prepareForAcquire;
- (void)apply:(NSDictionary *)info;
- (void)draw;
- (void)drawOnTick:(double)now;
- (void)redrawForStudioPlan;
- (BOOL)acceptsAquariumPointer;
- (void)clearAquariumPointer;
- (BOOL)canReportDesktop;
- (void)controllerProbe:(NSArray *)covered;
- (BOOL)coveredAt:(double)now;
- (id)snapshot;
- (id)remote;
@end
@implementation OrbitSurface {
    const SceneSpec *_scene;
    NightOffsets _pickerOffsets;
    Playback _mood;
    ninth::Cadence _cadence;
    double _last;
    CGDirectDisplayID _display;
    Mode _drawnScene;
    aquarium::Plan _drawnStudio;
    int _drawnLevel;
    double _coveredUntil;
    BOOL _desktopRequest, _desktopModeKnown, _inactive;
    BOOL _pointerInside;
    CGPoint _previousPointer;
    aquarium::GlassInput _draftPointer;
    double _pointerAt;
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
- (Mode)sceneMode { return _scene->mode; }
- (void)prepareForAcquire {
    _coveredUntil=0;
    _desktopRequest=NO;
    _desktopModeKnown=NO;
    _inactive=NO;
    [self clearAquariumPointer];
}
- (void)apply:(NSDictionary *)info {
    if(info[@"scene"]) for(const auto &spec:catalog) {
        if(inLibrary(spec.mode) && spec.poster && [info[@"scene"] isEqual:@(spec.id)]) {
            if(_scene!=&spec) {
                os_log(journal,"scene=%{public}s preview=%d",spec.id,_preview);
                [self clearAquariumPointer];
                // Start an independent picker preview on a recognisable
                // moment, even during the long open-water interval.
                if(_preview && isNocturne(spec.mode))
                    _pickerOffsets.seek(spec.mode,transport.cursor(CACurrentMediaTime()),0);
            }
            _scene=&spec;
        }
    }
    if(info[@"preview"]) _desktopRequest=[info[@"preview"] isEqual:@NO];
    if(info[@"presentationMode"]) {
        _mode=info[@"presentationMode"];
        _desktopModeKnown=YES;
    }
    if(info[@"activityState"]) {
        _suspended=[info[@"activityState"] isEqual:@"suspended"];
        _inactive=![info[@"activityState"] isEqual:@"active"];
    }
    if(![self acceptsAquariumPointer]) [self clearAquariumPointer];
    Stage stage=Stage::Desktop;
    if(!_preview) {
        if([_mode isEqual:@"idle"]) stage=Stage::Idle;
        else if([_mode isEqual:@"locked"] || locked) stage=Stage::Locked;
    }
    double now=CACurrentMediaTime();
    _mood.present(stage,now);
    if(stage!=Stage::Desktop || _suspended || _preview)_coveredUntil=0;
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
- (BOOL)acceptsAquariumPointer {
    // Older host requests may omit presentation details. They can still
    // render, but pointer sampling needs a confirmed desktop presentation.
    return aquariumOptions.pointer && AquaOptions::interactive(_scene->mode,studioPlan.habitat) && !aquariumOptions.close(_scene->mode) &&
        !_preview && _desktopRequest && _desktopModeKnown && [_mode isEqual:@"default"] &&
        _display && !_suspended && !_inactive && !_expires && !asleep && !locked && !paused;
}
- (void)clearAquariumPointer {
    if(_pointerInside) [_renderer leaveAquarium];
    _pointerInside=NO;
    _previousPointer=CGPointZero;
    _draftPointer.clear();
    _pointerAt=0;
}
- (void)sampleAquariumPointer:(double)now {
    if(![self acceptsAquariumPointer] || !CGDisplayIsActive(_display) || CGDisplayMirrorsDisplay(_display) ||
        !isUnlockedConsole()) {
        [self clearAquariumPointer];
        return;
    }
    CGRect bounds=CGDisplayBounds(_display);
    CGEventRef event=CGRectIsEmpty(bounds)?nullptr:CGEventCreate(nullptr);
    if(!event) { [self clearAquariumPointer]; return; }
    CGPoint point=CGEventGetLocation(event);
    CFRelease(event);
    if(!CGRectContainsPoint(bounds,point)) { [self clearAquariumPointer]; return; }

    if(_scene->mode==Mode::Studio){
        const auto size=bounds.size;
        CGPoint uv=CGPointMake((point.x-bounds.origin.x)/size.width,(point.y-bounds.origin.y)/size.height);
        _draftPointer.observe(uv.x,uv.y);
        if(_draftPointer.sample(now,size.width/size.height))[_renderer aquariumPointer:uv speed:_draftPointer.speed];
    }else if(!_pointerInside || !CGPointEqualToPoint(point,_previousPointer)) {
        double height=bounds.size.height;
        double speed=_pointerInside?hypot(point.x-_previousPointer.x,point.y-_previousPointer.y)/
            (height*std::max(.010,now-_pointerAt)):0.;
        CGPoint uv=CGPointMake((point.x-bounds.origin.x)/bounds.size.width,(point.y-bounds.origin.y)/height);
        [_renderer aquariumPointer:uv speed:speed];
    }
    _pointerInside=YES;
    _previousPointer=point;
    _pointerAt=now;
}
- (FrameSample)sampleAt:(double)now {
    [_renderer setDensity:densities.get(_scene->mode) forMode:_scene->mode];
    if(isAquarium(_scene->mode)) {
        _renderer.aquarium=aquariumOptions;
        _renderer.aquariumCue=aquariumCue;
        _renderer.aquariumTime=transport.cursor(now);
    }
    if(_scene->mode==Mode::Studio) _renderer.studioPlan=studioPlan;
    _renderer.wavePercent=wavePercent;
    _renderer.dragonPanel=dragonPanel;
    auto frame=transport.frame(now,_scene->period);
    if(isNocturne(_scene->mode))
        frame.seconds=(_preview?_pickerOffsets:nightOffsets).seconds(_scene->mode,transport.cursor(now));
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
    if([self coveredAt:now])return;
    bool desktop=!_preview && !locked && [_mode isEqual:@"default"];
    if(_cadence.due(now,_scene->mode,renderSpeed,desktop,visitor))[self draw];
}
- (void)redrawForStudioPlan {
    [self clearAquariumPointer];
    // The rate limit must not drop the only redraw when playback is paused.
    if(_preview) _last=0;
    if(!_suspended) [self draw];
}
- (void)draw {
    double now=CACurrentMediaTime();
    if(asleep || (_preview && _last>0 && now-_last<.1)) return;
    auto frame=[self sampleAt:now];
    id<CAMetalDrawable> drawable=[_layer nextDrawable];
    _renderer.atmosphere=frame.look;
    if(isAquarium(_scene->mode)) {
        if(drawable) [self sampleAquariumPointer:now];
        else [self clearAquariumPointer];
    }
    if(drawable && [_renderer renderTo:drawable.texture drawable:drawable time:frame.seconds mode:_scene->mode brightness:light]) {
        _last=CACurrentMediaTime();
        _drawnScene=_scene->mode;
        if(_drawnScene==Mode::Studio){
            _drawnStudio=_renderer.studioPlan;
            _drawnLevel=std::min(densities.get(Mode::Studio),aquarium::studioMaxLevel(_drawnStudio.habitat));
        }
        if(_renderer.draws==1 || _renderer.draws==48) os_log(journal,"presented %{public}lu frames preview=%d scene=%{public}s",(unsigned long)_renderer.draws,_preview,_scene->id);
    }
}
// A preview or a discarded layer must never suppress the desktop player.
- (BOOL)canReportDesktop {
    return !_preview && !_suspended && !_inactive && !asleep && !locked && !_expires && _last &&
        _drawnScene==_scene->mode && [_mode isEqual:@"default"] && (paused || CACurrentMediaTime()-_last<=1.5);
}
- (void)reportDesktop {
    if(![self canReportDesktop]) return;
    NSString *status=[NSString stringWithFormat:@"%u,%d,%.6f",_display,int(_drawnScene),CACurrentMediaTime()];
    if(_drawnScene==Mode::Studio)
        status=[status stringByAppendingFormat:@",%d,%s",_drawnLevel,aquarium::encode(_drawnStudio).c_str()];
    [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"local.asciibloom.wallpaper.live"
        object:status userInfo:nil deliverImmediately:YES];
}
- (BOOL)coveredAt:(double)now {
    return now<_coveredUntil && !locked && !_preview && !_expires && !_suspended &&
           _desktopRequest && _desktopModeKnown && [_mode isEqual:@"default"];
}
- (void)controllerProbe:(NSArray *)covered {
    // A desktop chosen in the app can cover a different system choice.
    // No permanent pause is stored. A lock, a recycled surface, an explicit
    // release or a missing heartbeat restores this surface's own cadence.
    const double now=CACurrentMediaTime();
    BOOL held=[self coveredAt:now];
    if(_display && [covered isKindOfClass:NSArray.class] && [covered containsObject:@(_display)] &&
       !_preview && !locked && [_mode isEqual:@"default"]){
        _coveredUntil=now+3.5;
        if([self coveredAt:now]){
            if(!held)[self clearAquariumPointer];
            return;
        }
    }
    _coveredUntil=0;
    if(held&&!asleep&&!_suspended)[self draw];
    [self reportDesktop];
}
- (id)snapshot {
    // Render from the same scene and clock, never from the user's desktop.
    [self clearAquariumPointer];
    CGSize px=_layer.drawableSize;
    size_t w=px.width,h=px.height;
    NSDictionary *properties=@{(id)kIOSurfaceWidth:@(w),(id)kIOSurfaceHeight:@(h),
      (id)kIOSurfaceBytesPerElement:@4,(id)kIOSurfacePixelFormat:@(0x42475241)};
    IOSurfaceRef buffer=IOSurfaceCreate((__bridge CFDictionaryRef)properties);
    if(!buffer) return nil;
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];
    desc.usage=MTLTextureUsageRenderTarget; desc.storageMode=MTLStorageModeShared;
    id<MTLTexture> out=[_layer.device newTextureWithDescriptor:desc iosurface:buffer plane:0];
    auto frame=[self sampleAt:CACurrentMediaTime()]; _renderer.atmosphere=frame.look;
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

static bool validAquariumCueTime(double time) {
    return time==-1e12 || (std::isfinite(time) && fabs(time)<=1e10);
}
static bool validBrightness(double value) { return value>=.5 && value<=1.35; }
static constexpr NSUInteger transportLimit=384;
static bool decodeStudioPlan(const std::string &wire,aquarium::Plan &plan) {
    if(wire.empty() || wire.size()>transportLimit) return false;
    for(const unsigned char c:wire) {
        if(!((c>='0' && c<='9') || (c>='A' && c<='Z') || (c>='a' && c<='z'))) return false;
    }
    return aquarium::decode(wire,plan);
}

static bool updateStudioPlan(const aquarium::Plan &plan,const std::string &wire,double anchor,NSUserDefaults *defaults) {
    // Only a complete, validated packet reaches this point. A late packet
    // must not overwrite a design already published at a newer anchor.
    if(wire.empty() || anchor<studioPlanAnchor) return false;
    studioPlanAnchor=anchor;
    NSString *encoded=@(wire.c_str());
    if([studioPlanWire isEqual:encoded]) return false;
    studioPlan=plan;
    studioPlanWire=encoded;
    [defaults setObject:encoded forKey:studioPlanKey];
    return true;
}

struct TransportPacket {
    double base=0,anchor=0,rate=0,lum=0;
    int strength=defaultWavePercent,columns=0,hidden=0,chapter=defaultDragon;
    unsigned long long bits=0;
    unsigned aquariumBits=0;
    AquaCue cue;
    int fields=0;
    std::string studioWire;
    aquarium::Plan studio{};

    bool hasAquarium() const { return fields>=13; }

    bool read(NSString *message,double now) {
        if(![message isKindOfClass:NSString.class] || message.length>transportLimit) return false;
        const NSUInteger length=[message lengthOfBytesUsingEncoding:NSUTF8StringEncoding];
        if(length>transportLimit) return false;
        const char *bytes=message.UTF8String;
        if(!bytes) return false;
        int consumed=0;
        fields=sscanf(bytes,"%lf,%lf,%lf,%lf,%d,%d,%llu,%d,%d,%u,%d,%lf,%lf%n",
            &base,&anchor,&rate,&lum,&strength,&columns,&bits,&hidden,&chapter,
            &aquariumBits,&cue.scene,&cue.show,&cue.knock,&consumed);
        if(fields<4 || (fields>=7 && bits>=Density::limit) || (fields>=9 && scroll::select(chapter)!=chapter) || strength<0 || strength>100 ||
            (fields>=8 && hidden!=0 && hidden!=1) || !std::isfinite(base) || fabs(base)>1e10 ||
            !std::isfinite(anchor) || fabs(anchor-now)>10 || !(rate==0 || rate==.5 || rate==1 || rate==1.5) ||
            !validBrightness(lum)) return false;
        // Read the original 4–9 fields and the optional aquarium settings
        // first. The Studio design is separately optional for older apps.
        if(fields<=9) return true;
        if(!hasAquarium() || !AquaOptions::valid(aquariumBits) ||
            (cue.scene!=0 && !isAquarium(Mode(cue.scene))) || !validAquariumCueTime(cue.show) ||
            !validAquariumCueTime(cue.knock)) return false;
        if(NSUInteger(consumed)==length) return true;
        if(NSUInteger(consumed)>length || bytes[consumed]!=',') return false;
        std::string encoded(bytes+consumed+1,length-consumed-1);
        if(!decodeStudioPlan(encoded,studio)) return false;
        studioWire=std::move(encoded);
        fields=14;
        return true;
    }
};

static void beginObserving() {
    if(observations) return;
    NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
    // A new lock-screen host may start before the controller replies.
    // Keep the last playing speed, never a temporary pause.
    NSInteger cols=[defaults integerForKey:@"inkColumns"];
    nightOffsets.restore([defaults objectForKey:nightOffsetsKey]);
    NSInteger packed=[defaults integerForKey:@"sceneDensities"];
    if([defaults objectForKey:@"sceneDensities"] && packed>=0 && packed<Density::limit)densities.bits=packed;
    else if(cols==576||cols==720||cols==864||cols==1008)densities.set(Mode::Inkwell,int(cols-576)/144);
    double saved=[defaults doubleForKey:@"playbackRate"];
    if(saved==.5 || saved==1 || saved==1.5){
        renderSpeed=saved;
        const double now=CACurrentMediaTime();
        if(!readPlaybackAnchor(transport,[defaults objectForKey:@"playbackAnchor"],now,saved))
            transport.rate(now,saved);
    }
    double savedBrightness=[defaults doubleForKey:brightnessKey];
    if(validBrightness(savedBrightness)) light=float(savedBrightness);
    if([defaults objectForKey:@"wavePercent"])
        wavePercent=std::clamp<int>(int([defaults integerForKey:@"wavePercent"]),0,100);
    dragonPanel=scroll::select(int([defaults integerForKey:@"dragonPanel"]));
    hideInkButterfly=[defaults boolForKey:@"hideInkButterfly"];
    NSInteger savedAquarium=[defaults integerForKey:aquariumOptionsKey];
    if(savedAquarium>=0 && NSUInteger(savedAquarium)<=std::numeric_limits<unsigned>::max())
        aquariumOptions=AquaOptions::decode(unsigned(savedAquarium));
    NSString *savedStudio=[defaults objectForKey:studioPlanKey];
    if([savedStudio isKindOfClass:NSString.class] && savedStudio.length<=transportLimit) {
        const char *bytes=savedStudio.UTF8String;
        aquarium::Plan restored;
        if(bytes && decodeStudioPlan({bytes,[savedStudio lengthOfBytesUsingEncoding:NSUTF8StringEncoding]},restored)) {
            studioPlan=restored;
            studioPlanWire=[savedStudio copy];
        }
    }
    inkSession.speed(CACurrentMediaTime(),renderSpeed);
    NSDictionary *session=CFBridgingRelease(CGSessionCopyCurrentDictionary());
    if([session[@"CGSSessionScreenIsLocked"] boolValue]){
        locked=YES;
        notifyFlight(true,CACurrentMediaTime());
    }
    observations=YES; slots=[NSMutableDictionary dictionary]; bindings=[NSMutableDictionary dictionary];
    NSOperationQueue *main=NSOperationQueue.mainQueue;
    NSNotificationCenter *ws=NSWorkspace.sharedWorkspace.notificationCenter;
    [ws addObserverForName:NSWorkspaceScreensDidSleepNotification object:nil queue:main usingBlock:^(NSNotification *){
        asleep=YES;
        for(OrbitSurface *s in slots.allValues) [s clearAquariumPointer];
        reschedule(); os_log(journal,"display sleep");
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
    [dc addObserverForName:@"local.asciibloom.wallpaper.probe" object:nil queue:main usingBlock:^(NSNotification *n){
        for(OrbitSurface *s in bindings.allValues) [s controllerProbe:n.userInfo[@"covered"]];
    }];
    [dc addObserverForName:prefsNote object:nil queue:main usingBlock:^(NSNotification *n){
        TransportPacket packet;
        double now=CACurrentMediaTime();
        if(!packet.read(n.object,now)) return;
        const auto &[base,anchor,rate,lum,strength,columns,hidden,chapter,bits,aquariumBits,cue,fields,studioWire,studio]=packet;
        BOOL butterflyChanged=fields>=8 && hideInkButterfly!=BOOL(hidden);
        transport.sync(base,anchor,rate);
        if(nightOffsets.restore(n.userInfo[nightOffsetsKey]) &&
           ![nightOffsets.record() isEqual:[defaults objectForKey:nightOffsetsKey]])
            [defaults setObject:nightOffsets.record() forKey:nightOffsetsKey];
        savePlaybackAnchor(defaults,base,anchor,rate);
        inkSession.speed(now,rate);
        if(rate==0&&fabs(base-78)<.001)inkSession.hold(now);
        if(fields>=7)densities.bits=bits;
        else if(fields==6 && (columns==576||columns==720||columns==864||columns==1008))
            densities.set(Mode::Inkwell,(columns-576)/144);
        if([defaults integerForKey:@"sceneDensities"]!=NSInteger(densities.bits) || ![defaults objectForKey:@"sceneDensities"])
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
        if(packet.hasAquarium()) {
            aquariumOptions=AquaOptions::decode(aquariumBits);
            aquariumCue=cue;
            if([defaults integerForKey:aquariumOptionsKey]!=aquariumBits)
                [defaults setInteger:aquariumBits forKey:aquariumOptionsKey];
        }
        if(rate>0 && [defaults doubleForKey:@"playbackRate"]!=rate)
            [defaults setDouble:rate forKey:@"playbackRate"];
        if([defaults doubleForKey:brightnessKey]!=lum)
            [defaults setDouble:lum forKey:brightnessKey];
        bool studioChanged=updateStudioPlan(studio,studioWire,anchor,defaults);
        light=lum; renderSpeed=rate; paused=rate==0;
        os_log(journal,"playback rate=%.2f, wave=%d, paused=%d",rate,wavePercent,paused);
        if(paused && fabs(base-waveKeySecond)<.001) os_log(journal,"reference shutter at 10 seconds");
        for(OrbitSurface *s in slots.allValues) {
            if(studioChanged && s.sceneMode==Mode::Studio) [s redrawForStudioPlan];
            else {
                if(![s acceptsAquariumPointer]) [s clearAquariumPointer];
                if(!s.suspended) [s draw];
            }
        }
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
        [s prepareForAcquire];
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
            [s clearAquariumPointer];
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
    CGDirectDisplayID display=CGMainDisplayID();
    OrbitSurface *s=[[OrbitSurface alloc] initWithRequest:@{@"width":@960,@"height":@540,@"scale":@1,@"display":@(display)}];
    if(!s.remote) return 3;
    [s apply:@{@"presentationMode":@"default",@"activityState":@"suspended"}];
    [s apply:@{@"presentationMode":@"locked",@"activityState":@"suspended"}];
    [s apply:@{@"presentationMode":@"locked",@"activityState":@"active"}];
    if(s.suspended) return 6;
    [s draw];
    id snap=[s snapshot];
    if(!snap) return 4;
    NSLog(@"context %@ snapshot %@, Metal draws=%lu",NSStringFromClass([s.remote class]),NSStringFromClass([snap class]),(unsigned long)s.renderer.draws);
    if(s.renderer.draws<2 || BloomScenes().count!=14 || BloomScenes().count!=std::size(libraryOrder))return 5;
    NSArray *identifiers=[BloomScenes() valueForKey:@"id"];
    for(const auto &spec: ::catalog)
        if([identifiers containsObject:@(spec.id)]!=inLibrary(spec.mode))return 55;
    [s apply:@{@"presentationMode":@"default",@"activityState":@"active"}];
    [s draw];
    if(!s.canReportDesktop)return 27;
    [s apply:@{@"activityState":@"inactive"}];
    if(s.canReportDesktop)return 28;
    [s apply:@{@"activityState":@"active"}];
    locked=YES;
    if(s.canReportDesktop)return 29;
    locked=NO;
    asleep=YES;
    if(s.canReportDesktop)return 30;
    asleep=NO;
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
    for(const auto &spec: ::catalog)if(inLibrary(spec.mode) && isNocturne(spec.mode)){
        for(NSString *stage in @[@"idle",@"locked",@"default"]){
            [s apply:@{@"scene":@(spec.id),@"presentationMode":stage}];
            if(s.sceneMode!=spec.mode || ![s snapshot])return 53;
        }
    }
    NSLog(@"Night Train verified in idle, locked and desktop presentations");

    NSArray<NSString *> *legacy=@[@"78",@"100000",@"0.5",@"1",@"25",@"864",@"3",@"0",@"7"];
    for(NSUInteger count=4;count<=legacy.count;count++) {
        TransportPacket packet;
        NSString *message=[[legacy subarrayWithRange:NSMakeRange(0,count)] componentsJoinedByString:@","];
        if(!packet.read(message,100000) || packet.fields!=int(count)) return 18;
    }
    // The 32-bit aquarium word is preserved beneath four more pairs of bits.
    // Reject a wider value instead of silently wrapping into a legacy grid.
    TransportPacket top;
    if(!top.read(@"78,100000,0.5,1,25,864,4294967295",100000) || top.bits!=UINT32_MAX)return 47;
    if(!top.read(@"78,100000,0.5,1,25,864,1099511627775",100000) || top.bits!=Density::limit-1)return 52;
    for(NSString *bad in @[@"78,100000,0.5,1,25,864,1099511627776",@"78,100000,0.5,1,25,864,-1"]){
        TransportPacket invalid;
        if(invalid.read(bad,100000))return 48;
    }
    AquaOptions options;
    if(options.pointer || aquariumOptions.pointer) return 19;
    options.pointer=true;
    options.strain=2;
    options.setClose(Mode::Garden,true);
    NSString *prefix=[legacy componentsJoinedByString:@","];
    NSString *message=[prefix stringByAppendingFormat:@",%u,%d,100000.123456789,-1000000000000",options.packed(),int(Mode::Haoliang)];
    TransportPacket packet;
    if(!packet.read(message,100000) || !packet.hasAquarium() || packet.aquariumBits!=options.packed() ||
       packet.cue.scene!=int(Mode::Haoliang) || packet.cue.show!=100000.123456789 || packet.cue.knock!=-1e12) return 20;
    for(NSString *suffix in @[@",1,9",@",3,9,0,-1000000000000",@",1,8,0,-1000000000000",@",1,9,inf,0"]) {
        TransportPacket invalid;
        if(invalid.read([prefix stringByAppendingString:suffix],100000)) return 21;
    }
    if(!validBrightness(.55) || !validBrightness(1.32) || validBrightness(0) || validBrightness(NAN)) return 31;

    NSDictionary *console=@{(__bridge NSString *)kCGSessionOnConsoleKey:@YES,
                            (__bridge NSString *)kCGSessionLoginDoneKey:@YES};
    NSMutableDictionary *lockedConsole=[console mutableCopy];
    lockedConsole[@"CGSSessionScreenIsLocked"]=@YES;
    if(!isUnlockedConsole(console) || isUnlockedConsole(lockedConsole) || isUnlockedConsole(@{})) return 22;

    aquariumOptions=AquaOptions::decode(packet.aquariumBits);
    aquariumCue=packet.cue;
    double mediaTime=1234567.123456789;
    transport.sync(mediaTime,CACurrentMediaTime(),0);
    for(const auto &spec: ::catalog) if(isAquarium(spec.mode)) {
        for(NSString *stage in @[@"idle",@"locked",@"default"]) {
            [s apply:@{@"scene":@(spec.id),@"presentationMode":stage,@"preview":@NO,@"activityState":@"active"}];
            BOOL accepts=display && [stage isEqual:@"default"] && !options.close(spec.mode) &&
                         spec.mode!=Mode::Arowana && !(spec.mode==Mode::Studio && studioPlan.habitat==4);
            if(s.acceptsAquariumPointer!=accepts) return 23;
            if(s.sceneMode!=spec.mode || ![s snapshot] || s.renderer.aquariumTime!=mediaTime ||
               s.renderer.aquarium.packed()!=options.packed() || s.renderer.aquariumCue.show!=packet.cue.show) return 24;
        }
    }
    for(NSDictionary *update in @[@{@"preview":@YES},@{@"activityState":@"inactive"},@{@"activityState":@"suspended"}]) {
        [s apply:@{@"presentationMode":@"default",@"preview":@NO,@"activityState":@"active"}];
        [s apply:update];
        if(s.acceptsAquariumPointer) return 25;
    }
    [s prepareForAcquire];
    [s apply:@{@"activityState":@"active"}];
    if(s.acceptsAquariumPointer) return 26;

    [s apply:@{@"scene":@"studio",@"presentationMode":@"default",@"preview":@NO}];
    const std::string initialStudio=aquarium::encode(aquarium::recommended(7));
    if(s.sceneMode!=Mode::Studio || ![s snapshot] || aquarium::encode(s.renderer.studioPlan)!=initialStudio) return 32;
    OrbitSurface *picker=[[OrbitSurface alloc] initWithRequest:@{@"width":@576,@"height":@324,@"scale":@1,@"preview":@YES}];
    for(const auto &spec: ::catalog)if(inLibrary(spec.mode) && isNocturne(spec.mode)){
        [picker apply:@{@"scene":@(spec.id),@"preview":@YES}];
        double t=[picker sampleAt:CACurrentMediaTime()].seconds;
        if(fabs(t-nightMoments[nightIndex(spec.mode)][0].time)>.1 || ![picker snapshot])return 54;
    }
    [picker apply:@{@"scene":@"studio",@"presentationMode":@"default",@"preview":@YES}];
    if(!picker.remote || picker.acceptsAquariumPointer || ![picker snapshot] ||
       aquarium::encode(picker.renderer.studioPlan)!=initialStudio) return 33;

    auto studioMessage=[&](const std::string &wire,double anchor){
        return [NSString stringWithFormat:@"78,%.0f,0.5,1,25,864,3,0,7,%u,0,-1000000000000,-1000000000000,%@",
            anchor,options.packed(),@(wire.c_str())];
    };
    const std::string published=aquarium::encode(aquarium::recommended(0));
    NSString *newMessage=studioMessage(published,100001);
    TransportPacket updated;
    if(published==initialStudio || !updated.read(newMessage,100001) || updated.fields!=14 ||
       !updated.hasAquarium() || !updateStudioPlan(updated.studio,updated.studioWire,updated.anchor,nil)) return 34;
    paused=YES;
    [s redrawForStudioPlan];
    if(![s snapshot] || aquarium::encode(s.renderer.studioPlan)!=published) return 35;
    [s apply:@{@"presentationMode":@"locked"}];
    [picker redrawForStudioPlan];
    if(s.acceptsAquariumPointer || ![s snapshot] || ![picker snapshot] ||
       aquarium::encode(s.renderer.studioPlan)!=published || aquarium::encode(picker.renderer.studioPlan)!=published) return 36;
    paused=NO;

    TransportPacket stale;
    if(!stale.read(studioMessage(initialStudio,100000),100001) ||
       updateStudioPlan(stale.studio,stale.studioWire,stale.anchor,nil) ||
       updateStudioPlan(packet.studio,packet.studioWire,packet.anchor,nil)) return 37;
    unichar zero=0;
    NSString *embeddedNul=[newMessage stringByAppendingString:[NSString stringWithCharacters:&zero length:1]];
    NSString *oversized=[newMessage stringByPaddingToLength:transportLimit+1 withString:@"a" startingAtIndex:0];
    std::string invalidStock=published;
    invalidStock.replace(3,2,"ff");
    for(NSString *bad in @[studioMessage("",100002),studioMessage("notaplan",100002),
                           studioMessage(invalidStock,100002),[newMessage stringByAppendingString:@",EXTRA"],
                           embeddedNul,oversized]) {
        TransportPacket invalid;
        if(invalid.read(bad,100002)) return 38;
    }
    if(![s snapshot] || aquarium::encode(s.renderer.studioPlan)!=published) return 39;

    // Warm switch from the legacy wire to a portrait, then change light,
    // density and presentation. Never let a covered desktop pause a lock view.
    auto portrait=aquarium::recommended(13);
    portrait.framing=2;
    std::string wire=aquarium::encode(portrait);
    TransportPacket portraitPacket;
    if(wire.size()!=106 || !portraitPacket.read(studioMessage(wire,100003),100003) ||
        !updateStudioPlan(portraitPacket.studio,portraitPacket.studioWire,portraitPacket.anchor,nil))return 40;
    for(int n:{3,5,4,1,3}){
        densities.set(Mode::Studio,n);
        [s apply:@{@"presentationMode":@"default",@"preview":@NO,@"activityState":@"active"}];
        if(![s snapshot] || s.renderer.studioPlan!=portrait || s.acceptsAquariumPointer)return 41;
        if(![picker snapshot] || picker.renderer.studioPlan!=portrait)return 42;
    }
    if(display){
        [s controllerProbe:@[@(display)]];
        [picker controllerProbe:@[@(display)]];
        if(![s coveredAt:CACurrentMediaTime()]||[s coveredAt:CACurrentMediaTime()+5]||
           [picker coveredAt:CACurrentMediaTime()])return 43;
        [s apply:@{@"presentationMode":@"locked"}];
        if([s coveredAt:CACurrentMediaTime()] || ![s snapshot] || s.renderer.studioPlan!=portrait)return 44;
        [s apply:@{@"scene":@"haoliang",@"presentationMode":@"idle"}];
        if([s coveredAt:CACurrentMediaTime()] || ![s snapshot] || s.sceneMode!=Mode::Haoliang)return 45;
    }
    for(int h=10;h<aquarium::habitatCount;h++){
        auto choice=aquarium::recommended(h);
        auto payload=aquarium::encode(choice);
        TransportPacket design;
        if(!design.read(studioMessage(payload,100004+h),100004+h) || design.studio!=choice)return 49;
        densities.set(Mode::Studio,h%2?5:4);
        if(!updateStudioPlan(design.studio,design.studioWire,design.anchor,nil))return 50;
        [s apply:@{@"scene":@"studio",@"presentationMode":@"default",@"preview":@NO}];
        [s redrawForStudioPlan];
        if(![s snapshot] || s.renderer.studioPlan!=choice)return 46;
    }
    // A legacy scene can carry the high bit without changing its catalogue id.
    densities.set(Mode::Haoliang,5);
    [s apply:@{@"scene":@"haoliang",@"presentationMode":@"default",@"preview":@NO}];
    if(![s snapshot] || s.sceneMode!=Mode::Haoliang || !(densities.bits&0x80000000u))return 51;
    NSLog(@"Spring, portrait and open-water layouts, density updates, desktop coverage and Lock Screen handoff verified");

    [s apply:@{@"scene":@"orbit",@"presentationMode":@"default"}];
    if(![s snapshot])return 8;
    NSLog(@"All fourteen picker entries verified, including Night Train, nine dragon chapters and My Aquarium");
    NSLog(@"Legacy transport, double-precision aquarium clock and aquarium pointer gating verified");
    NSLog(@"Published Studio design reaches existing desktop, Lock Screen and picker surfaces; invalid and old plans are ignored");
    return 0;
}
