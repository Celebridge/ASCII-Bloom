#import "Renderer.h"
#import "Controls.h"
#import <ServiceManagement/ServiceManagement.h>
#import <CoreServices/CoreServices.h>
#import <QuartzCore/QuartzCore.h>
#include <algorithm>
#include "Playback.hpp"
#include "Catalog.hpp"
#import <os/log.h>
#include "Density.hpp"
#include "Scroll.hpp"

@interface DesktopWindow : NSWindow
@property(nonatomic,strong) NSNumber *displayNumber;
@end
@implementation DesktopWindow
- (BOOL)canBecomeKeyWindow { return NO; }
- (BOOL)canBecomeMainWindow { return NO; }
@end

@interface Canvas : MTKView
@property(nonatomic,strong) Renderer *renderer;
@end
@implementation Canvas
- (BOOL)isOpaque { return YES; }
@end

@interface Bloom : NSObject <NSApplicationDelegate>
@end
@implementation Bloom {
    NSStatusItem *_status;
    BloomControls *_controls;
    NSMenuItem *_pause,*_print,*_inkButterfly,*_chapters;
    NSMutableArray<DesktopWindow *> *_windows;
    NSTimer *_timer,*_poll;
    Playback _clock;
    ink::Session _ink;
    ninth::Passage _visitor;
    lens::Flight _flight;
    ninth::Cadence _cadence;
    NSMenuItem *_integration, *_exit;
    BOOL _native, _storeInitialized;
    NSMutableDictionary<NSNumber *,NSNumber *> *_liveDisplays;
    Mode _providerScene;
    NSDate *_storeDate;
    double _lastPush;
    BOOL _asleep, _paused, _testing, _hideInkButterfly;
    Mode _mode;
    double _elapsed, _lastTick;
    Density _density;
    NSInteger _speed, _brightness, _wavePercent, _dragonPanel;
    int _testFailures;
}

static const float speeds[]={.5f,1.f,1.5f};
static const float lights[]={.55f,1.f,1.32f};
static NSInteger level() { return CGWindowLevelForKey(kCGDesktopWindowLevelKey)+1; }

- (void)applicationDidFinishLaunching:(NSNotification *)note {
    _testing=[NSProcessInfo.processInfo.arguments containsObject:@"--smoke-test"];
    NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
    [prefs registerDefaults:@{@"tempo":@1,@"light":@1}];
    [prefs registerDefaults:@{@"wavePercent":@(defaultWavePercent)}];
    _wavePercent=_testing?defaultWavePercent:std::clamp<NSInteger>([prefs integerForKey:@"wavePercent"],0,100);
    _dragonPanel=_testing?defaultDragon:scroll::select(int([prefs integerForKey:@"dragonPanel"]));
    _hideInkButterfly=!_testing && [prefs boolForKey:@"hideInkButterfly"];
    NSInteger packed=[prefs integerForKey:@"sceneDensities"];
    if([prefs objectForKey:@"sceneDensities"] && packed>=0 && packed<Density::limit)_density.bits=unsigned(packed);
    else if([prefs objectForKey:@"inkIndex"])_density.set(Mode::Inkwell,int([prefs integerForKey:@"inkIndex"]));
    _speed=_testing?1:std::clamp<NSInteger>([prefs integerForKey:@"tempo"],0,2);
    _brightness=_testing?1:std::clamp<NSInteger>([prefs integerForKey:@"light"],0,2);
    _mode=restoredMode(int([prefs integerForKey:@"scene"]));
    if(!_testing && int(_mode)!=[prefs integerForKey:@"scene"])[prefs setInteger:int(_mode) forKey:@"scene"];
    if(_testing || [NSProcessInfo.processInfo.arguments containsObject:@"--black-hole"])
        _mode=Mode::BlackHole;
    _clock.rate(CACurrentMediaTime(),speeds[_speed]);
    _ink.speed(CACurrentMediaTime(),speeds[_speed]);
    [self makeMenu];
    if(!_testing)for(NSString *name in @[@"com.apple.screenIsLocked",@"com.apple.screenIsUnlocked"])
        [NSDistributedNotificationCenter.defaultCenter addObserver:self selector:@selector(changeSession:) name:name object:nil];
    if(!_testing) [self makeApplicationMenu];
    if(!_testing &&
       [NSFileManager.defaultManager fileExistsAtPath:[NSBundle.mainBundle.bundlePath stringByAppendingPathComponent:@"Contents/Extensions/BloomOrbit.appex"]]) {
        [NSDistributedNotificationCenter.defaultCenter addObserver:self selector:@selector(providerReady:) name:@"local.asciibloom.wallpaper.ready" object:nil];
        _liveDisplays=[NSMutableDictionary dictionary];
        [NSDistributedNotificationCenter.defaultCenter addObserver:self selector:@selector(providerLive:) name:@"local.asciibloom.wallpaper.live" object:nil];
        _poll=[NSTimer scheduledTimerWithTimeInterval:2.0 target:self selector:@selector(poll:) userInfo:nil repeats:YES];
        _poll.tolerance=.4;
        [self poll:nil];
    }
    NSNotificationCenter *app=NSNotificationCenter.defaultCenter;
    [app addObserver:self selector:@selector(onEvent:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    [app addObserver:self selector:@selector(onEvent:) name:NSWindowDidChangeOcclusionStateNotification object:nil];
    NSNotificationCenter *workspace=NSWorkspace.sharedWorkspace.notificationCenter;
    [workspace addObserver:self selector:@selector(onEvent:) name:NSWorkspaceScreensDidSleepNotification object:nil];
    [workspace addObserver:self selector:@selector(onEvent:) name:NSWorkspaceScreensDidWakeNotification object:nil];
    [workspace addObserver:self selector:@selector(onEvent:) name:NSWorkspaceActiveSpaceDidChangeNotification object:nil];
    [self rebuild];
    if(_testing) {
        [self performSelector:@selector(checkDesktop) withObject:nil afterDelay:1.25];
        return;
    }
    NSAppleEventDescriptor *event=NSAppleEventManager.sharedAppleEventManager.currentAppleEvent;
    NSAppleEventDescriptor *reason=[event paramDescriptorForKeyword:keyAEPropData];
    BOOL atLogin=reason.enumCodeValue==keyAELaunchedAsLogInItem || [event paramDescriptorForKeyword:keyAELaunchedAsLogInItem]!=nil;
    if(!atLogin && ![NSProcessInfo.processInfo.arguments containsObject:@"--background"])
        [self showControls:nil];
    [self pushPlayback];
}
- (void)makeApplicationMenu {
    NSMenu *bar=[NSMenu new];
    NSMenuItem *app=[bar addItemWithTitle:@"" action:NULL keyEquivalent:@""];
    NSMenu *main=[[NSMenu alloc] initWithTitle:@"ASCII Bloom"];
    app.submenu=main;
    [main addItemWithTitle:BloomText(@"关于 ASCII Bloom",@"About ASCII Bloom") action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [main addItem:NSMenuItem.separatorItem];
    NSMenuItem *open=[main addItemWithTitle:BloomText(@"打开控制窗口",@"Show Controls") action:@selector(showControls:) keyEquivalent:@"0"];
    open.target=self;
    [main addItemWithTitle:BloomText(@"关闭窗口",@"Close Window") action:@selector(performClose:) keyEquivalent:@"w"];
    [main addItem:NSMenuItem.separatorItem];
    [main addItemWithTitle:BloomText(@"隐藏 ASCII Bloom",@"Hide ASCII Bloom") action:@selector(hide:) keyEquivalent:@"h"];
    [main addItemWithTitle:BloomText(@"退出 ASCII Bloom",@"Quit ASCII Bloom") action:@selector(terminate:) keyEquivalent:@"q"];
    NSApp.mainMenu=bar;
}
- (void)syncPanel {
    _print.hidden=!isPainting(_mode);
    _chapters.hidden=_mode!=Mode::Dragons;
    [_controls setDragonPanel:_dragonPanel];
    _inkButterfly.hidden=_mode!=Mode::Inkwell;
    _inkButterfly.state=_hideInkButterfly?NSControlStateValueOff:NSControlStateValueOn;
    [_controls setDensity:_density.get(_mode) forMode:_mode];
    _print.title=_mode==Mode::Inkwell?BloomText(@"全卷定格",@"Freeze completed scroll"):_mode==Mode::Crane?BloomText(@"折光定格",@"Still light"):BloomText(@"原作定格 · 61.8034%",@"Freeze at 61.8034%");
    [_controls setHideInkButterfly:_hideInkButterfly];
    [_controls setWavePercent:_wavePercent];
    [_controls updateMode:_mode speed:_speed light:_brightness paused:_paused native:[self allNative]];
}
- (void)showControls:(id)sender {
    if(_testing) return;
    if(!_controls){
        _controls=[BloomControls new];
        if(!_controls)return;
        [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(panelClosed:)
            name:NSWindowWillCloseNotification object:_controls];
        __weak Bloom *owner=self;
        _controls.choose=^(NSInteger tag) {
            NSMenuItem *selection=[NSMenuItem new]; selection.tag=tag;
            [owner change:selection];
        };
        _controls.swell=^(NSInteger value){ [owner setWavePercent:value]; };
        _controls.freezePrint=^{ [owner freezePrint:nil]; };
        _controls.toggleInkButterfly=^{ [owner toggleButterfly:nil]; };
        _controls.playPause=^{ [owner toggle:nil]; };
        _controls.settings=^{ [owner openSettings:nil]; };
    }
    [self probeDesktop];
    [self syncPanel]; [_controls updateLogin];
    if(_controls.miniaturized) [_controls deminiaturize:nil];
    [_controls makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [self refresh]; [self paint:YES];
}
- (void)panelClosed:(NSNotification *)note {
    if(note.object!=_controls)return;
    [NSNotificationCenter.defaultCenter removeObserver:self name:NSWindowWillCloseNotification object:_controls];
    _controls=nil; // release the preview renderer and its caches
    [self refresh];
}
- (BOOL)applicationShouldHandleReopen:(NSApplication *)sender hasVisibleWindows:(BOOL)flag {
    [self showControls:nil]; return NO;
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender { return NO; }
- (void)applicationDidBecomeActive:(NSNotification *)note {
    [_controls updateLogin]; [self syncPanel];

}

- (NSMenuItem *)item:(NSString *)title action:(SEL)action tag:(NSInteger)tag menu:(NSMenu *)menu {
    NSMenuItem *item=[menu addItemWithTitle:title action:action keyEquivalent:@""];
    item.tag=tag; item.target=self;
    return item;
}
- (void)makeMenu {
    _status=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    NSImage *symbol=[NSImage imageNamed:@"OrbitTemplate"];
    if(symbol) {
        [symbol setTemplate:YES];
        symbol.size=NSMakeSize(20,18);
        _status.button.image=symbol;
        _status.button.imagePosition=NSImageOnly;
    } else {
        _status.button.title=@"</>";
    }
    _status.button.accessibilityLabel=@"ASCII Bloom";
    _status.button.toolTip=BloomText(@"ASCII Bloom · 动态墙纸",@"ASCII Bloom · Live wallpaper");
    NSMenu *menu=[NSMenu new]; _status.menu=menu;
    _integration=[self item:BloomText(@"ASCII Bloom · 桌面模式",@"ASCII Bloom · Desktop") action:NULL tag:0 menu:menu];
    [self item:BloomText(@"打开控制窗口…",@"Show Controls…") action:@selector(showControls:) tag:0 menu:menu];
    [self item:BloomText(@"打开系统墙纸设置…",@"Wallpaper Settings…") action:@selector(openSettings:) tag:0 menu:menu];
    [menu addItem:NSMenuItem.separatorItem];
    [self item:BloomText(@"黑洞 · 灰阶",@"Orbit · Grayscale") action:@selector(change:) tag:12 menu:menu];
    [self item:BloomText(@"神奈川冲浪里",@"The Great Wave") action:@selector(change:) tag:13 menu:menu];
    [self item:BloomText(@"星月夜",@"The Starry Night") action:@selector(change:) tag:14 menu:menu];
    [self item:BloomText(@"日出·印象",@"Impression, Sunrise") action:@selector(change:) tag:15 menu:menu];
    [self item:BloomText(@"中秋帖",@"Mid-Autumn") action:@selector(change:) tag:16 menu:menu];
    [self item:BloomText(@"九龙图",@"Nine Dragons") action:@selector(change:) tag:17 menu:menu];
    [self item:BloomText(@"纸鹤",@"Paper Crane") action:@selector(change:) tag:18 menu:menu];
    _chapters=[self item:BloomText(@"九龙图取景",@"Choose a Chapter") action:NULL tag:0 menu:menu];
    _chapters.submenu=[NSMenu new];
    NSArray *titlesByChapter=chapterTitles();
    for(int j=0;j<dragonCount;j++)[self item:titlesByChapter[j] action:@selector(change:) tag:51+j menu:_chapters.submenu];
    _inkButterfly=[self item:BloomText(@"显示墨蝶",@"Show butterfly") action:@selector(toggleButterfly:) tag:0 menu:menu];
    NSMenuItem *density=[self item:BloomText(@"字符密度",@"Character Density") action:NULL tag:0 menu:menu];
    density.submenu=[NSMenu new];
    for(int j=0;j<4;j++)[self item:densityLabels(_mode)[j] action:@selector(change:) tag:40+j menu:density.submenu];
    [menu addItem:NSMenuItem.separatorItem];
    NSArray *titles=@[BloomText(@"播放速度",@"Playback Speed"),BloomText(@"画面亮度",@"Brightness")];
    NSArray *choices=@[@[BloomText(@"舒缓   0.5×",@"Slow   0.5×"),BloomText(@"标准   1×",@"Normal   1×"),BloomText(@"轻快   1.5×",@"Fast   1.5×")],@[BloomText(@"柔和",@"Soft"),BloomText(@"标准",@"Normal"),BloomText(@"明亮",@"Bright")]];
    for (int i=0;i<2;i++) {
        NSMenuItem *group=[self item:titles[i] action:NULL tag:0 menu:menu];
        group.submenu=[NSMenu new];
        for(int j=0;j<3;j++) [self item:choices[i][j] action:@selector(change:) tag:20+10*i+j menu:group.submenu];
    }
    _print=[self item:BloomText(@"原作定格 · 61.8034%",@"Freeze at 61.8034%") action:@selector(freezePrint:) tag:0 menu:menu];
    _pause=[self item:BloomText(@"暂停动画",@"Pause") action:@selector(toggle:) tag:0 menu:menu];
    [menu addItem:NSMenuItem.separatorItem];
    _exit=[self item:BloomText(@"退出并恢复原墙纸",@"Quit and Restore Wallpaper") action:@selector(quit:) tag:0 menu:menu];
    _exit.keyEquivalent=@"q";
    [self syncChecks:menu];
    [self syncPanel];
}
- (void)syncChecks:(NSMenu *)menu {
    for(NSMenuItem *item in menu.itemArray) {
        if(item.submenu) [self syncChecks:item.submenu];
        if(item.tag>=40&&item.tag<=43)item.title=densityLabels(_mode)[item.tag-40];
        if(item.tag>=10)
            item.state=(item.tag==10+int(_mode) || item.tag==20+_speed || item.tag==30+_brightness || item.tag==40+_density.get(_mode) || item.tag==50+_dragonPanel)
                      ? NSControlStateValueOn : NSControlStateValueOff;
    }
}
- (void)change:(NSMenuItem *)item {
    switch(item.tag/10) {
        case 1: _mode=restoredMode(int(item.tag-10)); break;
        case 2: _speed=item.tag%10; break;
        case 5: _dragonPanel=scroll::select(int(item.tag-50)); break;
        case 4: _density.set(_mode,int(item.tag%10)); break;
        case 3: _brightness=item.tag%10; break;
    }
    if(!_testing) {
        NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
        [prefs setInteger:int(_mode) forKey:@"scene"];
        [prefs setInteger:_density.bits forKey:@"sceneDensities"];
        [prefs setInteger:_dragonPanel forKey:@"dragonPanel"];
        [prefs setInteger:_speed forKey:@"tempo"];
        [prefs setInteger:_brightness forKey:@"light"];
    }
    _clock.rate(CACurrentMediaTime(),_paused?0:speeds[_speed]);
    _ink.speed(CACurrentMediaTime(),_paused?0:speeds[_speed]);
    [self pushPlayback];
    [self syncChecks:_status.menu];
    [self syncPanel];
    [self reconcileWindows];
    [self paint:YES];
}
- (void)setWavePercent:(NSInteger)value {
    if(_mode!=Mode::Kanagawa)return;
    _wavePercent=std::clamp<NSInteger>(value,0,100);
    if(!_testing)[NSUserDefaults.standardUserDefaults setInteger:_wavePercent forKey:@"wavePercent"];
    [_controls setWavePercent:_wavePercent];
    [self pushPlayback];
    [self paint:YES];
}
- (void)toggleButterfly:(id)sender {
    if(_mode!=Mode::Inkwell)return;
    _hideInkButterfly=!_hideInkButterfly;
    if(!_testing)[NSUserDefaults.standardUserDefaults setBool:_hideInkButterfly forKey:@"hideInkButterfly"];
    [self syncPanel];
    [self pushPlayback];
    [self paint:YES];
}
- (void)freezePrint:(id)sender {
    if(!isPainting(_mode))return;
    _paused=YES;
    if(_mode==Mode::Inkwell){ _ink.hold(CACurrentMediaTime());_ink.speed(CACurrentMediaTime(),0); }
    _clock.sync(stillSecond(_mode),CACurrentMediaTime(),0.);
    _pause.title=BloomText(@"继续播放",@"Play");
    [self syncPanel]; [self pushPlayback]; [self refresh]; [self paint:YES];
}
- (void)toggle:(id)sender {
    _paused=!_paused;
    _clock.rate(CACurrentMediaTime(),_paused?0:speeds[_speed]);
    _ink.speed(CACurrentMediaTime(),_paused?0:speeds[_speed]);
    [self pushPlayback];
    [self syncPanel];
    _pause.title=_paused?BloomText(@"继续播放",@"Play"):BloomText(@"暂停动画",@"Pause");
    [self refresh];
}
- (void)quit:(id)sender { [NSApp terminate:nil]; }

- (void)openSettings:(id)sender {
    [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:@"x-apple.systempreferences:com.apple.Wallpaper-Settings.extension"]];
}
- (void)providerReady:(NSNotification *)note {
    if(CACurrentMediaTime()-_lastPush>.4) [self pushPlayback];
}
- (void)pushPlayback {
    if(_testing) return;
    double now=CACurrentMediaTime(); _lastPush=now;
    NSString *values=[NSString stringWithFormat:@"%.9f,%.9f,%.2f,%.2f,%ld,%ld,%u,%d,%ld",_clock.cursor(now),now,_paused?0.:double(speeds[_speed]),double(lights[_brightness]),(long)_wavePercent,(long)_density.inkColumns(),_density.bits,int(_hideInkButterfly),(long)_dragonPanel];
    [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"local.asciibloom.wallpaper.transport" object:values userInfo:nil deliverImmediately:YES];
}
// The system store records intent. A relaunched app can cause macOS to
// invalidate the extension without changing that store. Verify live frames
// independently on each display, even when the settings file is unchanged.
- (void)providerLive:(NSNotification *)note {
    if(!_native || ![note.object isKindOfClass:NSString.class] || [note.object length]>80)return;
    unsigned display; int scene; double stamp;
    if(sscanf([note.object UTF8String],"%u,%d,%lf",&display,&scene,&stamp)!=3 ||
       scene!=int(_providerScene) || !std::isfinite(stamp) || fabs(CACurrentMediaTime()-stamp)>1)return;
    if(!display && NSScreen.screens.count==1)
        display=[NSScreen.screens.firstObject.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
    if(!display)return;
    BOOL first=!_liveDisplays[@(display)];
    _liveDisplays[@(display)]=@(stamp);
    if(first){
        os_log(OS_LOG_DEFAULT,"ASCII Bloom: native desktop confirmed, scene=%d",scene);
        [self reconcileWindows]; [self syncPanel];
    }
}
- (BOOL)nativeFor:(NSWindow *)window {
    NSNumber *number=((DesktopWindow *)window).displayNumber;
    return _native && _mode==_providerScene && number && _liveDisplays[number]!=nil;
}
- (BOOL)allNative {
    for(NSWindow *window in _windows)if(![self nativeFor:window])return NO;
    return _windows.count>0;
}
- (void)probeDesktop {
    if(!_native || _asleep || _ink.locked())return;
    [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"local.asciibloom.wallpaper.probe"
        object:nil userInfo:nil deliverImmediately:YES];
    BOOL expired=NO;
    for(NSNumber *display in _liveDisplays.allKeys){
        if(CACurrentMediaTime()-_liveDisplays[display].doubleValue>3.5){
            [_liveDisplays removeObjectForKey:display];expired=YES;
        }
    }
    if(expired){
        os_log(OS_LOG_DEFAULT,"ASCII Bloom: desktop confirmation expired, using app renderer");
        [self reconcileWindows]; [self syncPanel]; [self paint:YES];
    }
}
- (void)poll:(NSTimer *)sender {
    [self probeDesktop];
    // Observe the current global assignment. Never write the system store.
    NSString *file=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/com.apple.wallpaper/Store/Index.plist"];
    NSDate *modified=[NSFileManager.defaultManager attributesOfItemAtPath:file error:nil].fileModificationDate;
    if(!modified || [modified isEqual:_storeDate]) return;
    NSDictionary *doc=[NSDictionary dictionaryWithContentsOfFile:file];
    if(!doc) return;
    BOOL alreadyKnown=_storeInitialized; _storeInitialized=YES;
    _storeDate=modified;
    NSArray *choices=doc[@"AllSpacesAndDisplays"][@"Desktop"][@"Content"][@"Choices"];
    BOOL selected=NO;
    Mode chosen=Mode::BlackHole;
    for(NSDictionary *choice in choices) {
        if(![choice[@"Provider"] isEqual:@"local.asciibloom.wallpaper.orbit"]) continue;
        selected=YES;
        NSData *data=choice[@"Configuration"];
        if([data isKindOfClass:NSData.class]) for(const auto &spec:catalog) {
            if(spec.poster && [data isEqual:[@(spec.id) dataUsingEncoding:NSUTF8StringEncoding]])
                chosen=spec.mode;
        }
    }
    if(selected==_native && (!selected || chosen==_providerScene)) return;
    // Follow an explicit selection in System Settings; keep an app-only
    // desktop override when only the timestamp of the store has changed.
    if(selected && (alreadyKnown || _mode==Mode::BlackHole || isPainting(_mode))) {
        _mode=chosen;
        [NSUserDefaults.standardUserDefaults setInteger:int(chosen) forKey:@"scene"];
        [self syncChecks:_status.menu];
    }
    [_liveDisplays removeAllObjects];
    _providerScene=chosen;
    _native=selected;
    [self syncPanel];
    _integration.title=selected?BloomText(@"ASCII Bloom · 系统墙纸",@"ASCII Bloom · System Wallpaper"):BloomText(@"ASCII Bloom · 桌面模式",@"ASCII Bloom · Desktop");
    _exit.title=selected?BloomText(@"退出菜单栏，保留系统墙纸",@"Quit and Keep System Wallpaper"):BloomText(@"退出并恢复原墙纸",@"Quit and Restore Wallpaper");
    [self pushPlayback];
    [self probeDesktop];
    [self reconcileWindows];
    [self paint:YES];
}
- (void)reconcileWindows {
    for(DesktopWindow *window in _windows) {
        if([self nativeFor:window]) [window orderOut:nil];
        else if(!window.isVisible) [window orderFrontRegardless];
    }
    [self refresh];
}
- (void)changeSession:(NSNotification *)note {
    BOOL away=[note.name isEqual:@"com.apple.screenIsLocked"];
    _ink.present(away,CACurrentMediaTime());
    if(!away)[self probeDesktop];
    _flight.present(away,CACurrentMediaTime());
    _visitor.present(away?Stage::Locked:Stage::Desktop,CACurrentMediaTime());
}
- (void)onEvent:(NSNotification *)note {
    if([note.name isEqualToString:NSApplicationDidChangeScreenParametersNotification]) [self rebuild];
    else if([note.name isEqualToString:NSWorkspaceScreensDidSleepNotification]) [self sleepDisplay];
    else if([note.name isEqualToString:NSWorkspaceScreensDidWakeNotification]) [self wakeDisplay];
    else {
        [self refresh];
        if(_paused && note.object==_controls) [self paint:YES];
    }
}
- (void)rebuild {
    [_timer invalidate]; _timer=nil;
    for (NSWindow *window in _windows) [window orderOut:nil];
    _windows=[NSMutableArray new];
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    NSString *shader=[NSBundle.mainBundle pathForResource:@"Ink" ofType:@"metal"];
    for(NSScreen *screen in NSScreen.screens) {
        Renderer *r=[[Renderer alloc] initWithDevice:device shader:shader];
        if(!r) {
            if(_testing) exit(2);
            NSAlert *alert=[NSAlert new];
            alert.messageText=BloomText(@"无法启动 ASCII Bloom",@"Could not start ASCII Bloom");
            alert.informativeText=BloomText(@"请检查 Mac 的 Metal 图形支持和应用内的 Ink.metal 文件。原墙纸未改变。",@"Check Metal support and the bundled Ink.metal file. Your system wallpaper has not changed.");
            [alert runModal]; [NSApp terminate:nil]; return;
        }
        DesktopWindow *win=[[DesktopWindow alloc] initWithContentRect:screen.frame styleMask:NSWindowStyleMaskBorderless
                                                            backing:NSBackingStoreBuffered defer:NO];
        win.displayNumber=screen.deviceDescription[@"NSScreenNumber"];
        win.level=level();
        win.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces |
                               NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle;
        win.ignoresMouseEvents=YES; win.hasShadow=NO; win.opaque=YES;
        win.backgroundColor=NSColor.blackColor; win.releasedWhenClosed=NO;
        win.animationBehavior=NSWindowAnimationBehaviorNone;
        win.hidesOnDeactivate=NO; win.canHide=NO;
        Canvas *view=[[Canvas alloc] initWithFrame:NSMakeRect(0,0,screen.frame.size.width,screen.frame.size.height) device:device];
        view.paused=YES; view.enableSetNeedsDisplay=NO; view.autoResizeDrawable=YES;
        view.colorPixelFormat=MTLPixelFormatBGRA8Unorm;
        view.renderer=r;
        win.contentView=view;
        [win setFrame:screen.frame display:NO];
        [_windows addObject:win];
        if(![self nativeFor:win]) [win orderFrontRegardless];
    }
    [self paint:YES];
    [self refresh];
}
- (void)paint:(BOOL)force {
    if(_asleep) return;
    float instant=_elapsed;
    if(_mode==Mode::BlackHole || isPainting(_mode)) {
        instant=_clock.frame(CACurrentMediaTime(),scenePeriod(_mode)).seconds;
    }
    ink::Frame inkFrame{};
    if(_mode==Mode::Inkwell){
        inkFrame=_ink.frame(CACurrentMediaTime());
        instant=inkFrame.pen;
        [_controls setInkFrame:inkFrame];
    }
    [_controls renderTime:instant];
    for(NSWindow *window in _windows) {
        if([self nativeFor:window])continue;
        if(!force && !(window.occlusionState & NSWindowOcclusionStateVisible)) continue;
        Canvas *view=(Canvas *)window.contentView;
        id<CAMetalDrawable> drawable=[(CAMetalLayer *)view.layer nextDrawable];
        if(_mode==Mode::Starry){
            auto event=_visitor.frame(CACurrentMediaTime());
            event.skyRate=speeds[_speed]; view.renderer.visitor=event;
        }
        if(_mode==Mode::BlackHole){
            Atmosphere look;
            look.trip=_flight.frame(CACurrentMediaTime());
            view.renderer.atmosphere=look;
        }
        view.renderer.dragonPanel=_dragonPanel;
        view.renderer.inkFrame=inkFrame;
        view.renderer.hideInkButterfly=_hideInkButterfly;
        [view.renderer setDensity:_density.get(_mode) forMode:_mode]; view.renderer.wavePercent=_wavePercent;
        if(drawable && [view.renderer renderTo:drawable.texture drawable:drawable time:instant
                                       mode:_mode brightness:lights[_brightness]] && force)
            os_log(OS_LOG_DEFAULT,"ASCII Bloom: app desktop drew scene=%d at %.2f",int(_mode),instant);
    }
}
- (void)tick:(NSTimer *)timer {
    double now=CACurrentMediaTime();
    _elapsed+=std::clamp(now-_lastTick,0.,.15)*speeds[_speed];
    _lastTick=now;
    if(_cadence.due(now,_mode,speeds[_speed],!_visitor.locked(),_visitor))
        [self paint:NO];
}
- (void)refresh {
    BOOL visible=NO;
    for(NSWindow *window in _windows) visible|=!!(window.occlusionState & NSWindowOcclusionStateVisible);
    if([self allNative])visible=NO;
    visible|=_controls.isVisible && (_controls.occlusionState & NSWindowOcclusionStateVisible);
    if(!visible || _paused || _asleep) {
        [_timer invalidate]; _timer=nil;
    } else if(!_timer) {
        _lastTick=CACurrentMediaTime();
        _timer=[NSTimer timerWithTimeInterval:1./24 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
        _timer.tolerance=.003;
        [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
    }
}
- (void)sleepDisplay { _asleep=YES; [self refresh]; }
- (void)wakeDisplay {
    _asleep=NO;
    [self probeDesktop];
    _flight.wake(CACurrentMediaTime());
    _cadence.wake(CACurrentMediaTime());
    [self paint:YES]; [self refresh];
}
- (void)applicationWillTerminate:(NSNotification *)note {
    [_controls orderOut:nil];
    [_timer invalidate]; _timer=nil;
    [_poll invalidate]; _poll=nil;
    [NSDistributedNotificationCenter.defaultCenter removeObserver:self];
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [NSWorkspace.sharedWorkspace.notificationCenter removeObserver:self];
    for(NSWindow *window in _windows) [window orderOut:nil];
    [NSStatusBar.systemStatusBar removeStatusItem:_status];
}

// A short opt-in run that uses the real desktop windows and menu actions.
// Only our own windows are queried. No screen capture or permission prompts.
- (void)checkDesktop {
    int desktop=CGWindowLevelForKey(kCGDesktopWindowLevelKey);
    int icons=CGWindowLevelForKey(kCGDesktopIconWindowLevelKey);
    BloomControls *panel=[BloomControls new];
    if(!panel || !panel.canBecomeKeyWindow) _testFailures++;
    [panel updateMode:Mode::BlackHole speed:1 light:1 paused:NO native:YES];
    if(!_windows.count || !_status.button || !_status.button.image.isTemplate) _testFailures++;
    NSLog(@"Menu icon template %d, point size %@, representations %lu",
          _status.button.image.isTemplate,NSStringFromSize(_status.button.image.size),
          (unsigned long)_status.button.image.representations.count);
    for(NSWindow *window in _windows) {
        Canvas *view=(Canvas *)window.contentView;
        NSArray *own=(__bridge_transfer NSArray *)CGWindowListCopyWindowInfo(
            kCGWindowListOptionIncludingWindow,window.windowNumber);
        NSDictionary *info=own.firstObject;
        int reported=[info[(id)kCGWindowLayer] intValue];
        BOOL onScreen=[info[(id)kCGWindowIsOnscreen] boolValue];
        BOOL visible=!!(window.occlusionState&NSWindowOcclusionStateVisible);
        NSLog(@"Desktop %d < window %d < icons %d | on screen %d, mouse passthrough %d, visible %d, frames %lu, Metal %@",
              desktop,reported,icons,onScreen,window.ignoresMouseEvents,visible,
              (unsigned long)view.renderer.draws,NSStringFromSize(view.drawableSize));
        if(!(desktop<reported && reported<icons && window.ignoresMouseEvents &&
             !window.canBecomeKeyWindow && view.renderer.draws>0 &&
             (!visible || view.renderer.draws>1) && NSEqualRects(window.frame,window.screen.frame))) _testFailures++;
    }
    [self toggle:nil];
    if(_timer || !_paused) _testFailures++;
    if(_mode!=Mode::BlackHole || [_status.menu itemWithTag:12].state!=NSControlStateValueOn) _testFailures++;
    for(int scene=2;scene<=int(Mode::Crane);scene++) {
        [self change:[_status.menu itemWithTag:10+scene]];
        if(int(_mode)!=scene || [_status.menu itemWithTag:10+scene].state!=NSControlStateValueOn) _testFailures++;
    }
    for(int chapter:{1,9,defaultDragon}){
        [self change:[_status.menu itemWithTag:17]];
        [self change:[_chapters.submenu itemWithTag:50+chapter]];
        if(_dragonPanel!=chapter || _chapters.hidden)_testFailures++;
        [self freezePrint:nil];
        if(fabs(_clock.frame(CACurrentMediaTime(),dragonPeriod).seconds-stillSecond(_mode))>.0001)_testFailures++;
    }
    [self change:[_status.menu itemWithTag:16]];
    [self freezePrint:nil];
    if(!_paused || _clock.frame(CACurrentMediaTime(),88).seconds!=78) _testFailures++;
    [self toggle:nil];
    [self sleepDisplay];
    if(_timer) _testFailures++;
    [self wakeDisplay];
    [self performSelector:@selector(endTest) withObject:nil afterDelay:.65];
}
- (void)endTest {
    Canvas *view=(Canvas *)_windows.firstObject.contentView;
    NSLog(@"Seven scenes, chapter selection, pause/resume and simulated display sleep/wake, total frames %lu, failures %d",
          (unsigned long)view.renderer.draws,_testFailures);
    if(_testFailures) exit(3);
    [self quit:nil];
}
@end

int main() {
    @autoreleasepool {
        NSApplication *app=NSApplication.sharedApplication;
        BOOL test=[NSProcessInfo.processInfo.arguments containsObject:@"--smoke-test"];
        [app setActivationPolicy:test?NSApplicationActivationPolicyAccessory:NSApplicationActivationPolicyRegular];
        __attribute__((objc_precise_lifetime)) Bloom *delegate=[Bloom new];
        app.delegate=delegate;
        [app run];
        (void)delegate;
    }
    return 0;
}
