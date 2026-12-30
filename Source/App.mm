#import "Renderer.h"
#import "Controls.h"
#import "Studio.h"
#import "ConsoleState.h"
#import <ServiceManagement/ServiceManagement.h>
#import <CoreServices/CoreServices.h>
#import <QuartzCore/QuartzCore.h>
#include <algorithm>
#include <climits>
#include "Playback.hpp"
#import "PlaybackAnchor.h"
#import "NightMoments.h"
#include "Catalog.hpp"
#import <os/log.h>
#include "Density.hpp"
#include "Aquarium/GlassInput.hpp"
#include "Scroll.hpp"

@interface DesktopWindow : NSWindow
@property(nonatomic,strong) NSNumber *displayNumber;
@property(nonatomic,assign) Mode drawnMode;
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

@interface Bloom : NSObject <NSApplicationDelegate, NSMenuItemValidation>
@end
@implementation Bloom {
    NSStatusItem *_status;
    NSMenu *_menu;
    BloomControls *_controls;
    BloomStudio *_studio;
    NSMenuItem *_pause,*_print,*_inkButterfly,*_chapters;
    NSMenuItem *_artworks,*_aquariums,*_aquariumActions,*_strains,*_closeUp,*_display,*_tap,*_pointer,*_editAquarium;
    NSMutableArray<DesktopWindow *> *_windows;
    NSTimer *_timer,*_poll,*_readyReply;
    Playback _clock;
    NightOffsets _nights;
    ink::Session _ink;
    ninth::Passage _visitor;
    lens::Flight _flight;
    ninth::Cadence _cadence;
    NSMenuItem *_integration, *_exit;
    BOOL _native, _receivedProviderReady;
    NSMutableDictionary<NSNumber *,NSNumber *> *_liveDisplays;
    Mode _providerScene;
    NSDate *_storeDate;
    NSNumber *_lastSystemScene;
    double _lastPush;
    BOOL _asleep, _paused, _testing, _hideInkButterfly;
    Mode _mode;
    double _lastTick;
    AquaOptions _aquarium;
    AquaCue _aquaCue;
    aquarium::Plan _studioPlan;
    bool _hasPublishedStudio;
    __weak DesktopWindow *_pointerWindow;
    NSPoint _priorPointer;
    aquarium::GlassInput _draftPointer;
    Density _density;
    NSInteger _speed, _brightness, _wavePercent, _dragonPanel;
    int _testFailures;
}

static const float speeds[]={.5f,1.f,1.5f};
static const float lights[]={.55f,1.f,1.32f};
static constexpr double readyReplyInterval=.4;
static NSString *const studioPlanKey=@"studioPlanV1";
static NSInteger level() { return CGWindowLevelForKey(kCGDesktopWindowLevelKey)+1; }

static aquarium::Plan restoredStudioPlan(NSString *saved,bool *published=nullptr) {
    if(published)*published=false;
    if([saved isKindOfClass:NSString.class] && saved.length<=384) {
        const char *bytes=saved.UTF8String;
        aquarium::Plan plan;
        if(bytes && aquarium::decode({bytes,[saved lengthOfBytesUsingEncoding:NSUTF8StringEncoding]},plan)) {
            if(published)*published=true;
            return plan;
        }
    }
    return aquarium::recommended(7);
}

- (instancetype)init {
    if((self=[super init])) _studioPlan=aquarium::recommended(7);
    return self;
}

- (void)applicationDidFinishLaunching:(NSNotification *)note {
    _testing=[NSProcessInfo.processInfo.arguments containsObject:@"--smoke-test"];
    NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
    [prefs registerDefaults:@{@"tempo":@1,@"light":@1}];
    [prefs registerDefaults:@{@"wavePercent":@(defaultWavePercent)}];
    _wavePercent=_testing?defaultWavePercent:std::clamp<NSInteger>([prefs integerForKey:@"wavePercent"],0,100);
    _dragonPanel=_testing?defaultDragon:scroll::select(int([prefs integerForKey:@"dragonPanel"]));
    _hideInkButterfly=!_testing && [prefs boolForKey:@"hideInkButterfly"];
    if(!_testing){
        _nights.restore([prefs objectForKey:nightOffsetsKey]);
        NSInteger packed=[prefs integerForKey:@"sceneDensities"];
        if([prefs objectForKey:@"sceneDensities"] && packed>=0 && packed<Density::limit)_density.bits=packed;
        else if([prefs objectForKey:@"inkIndex"])_density.set(Mode::Inkwell,int([prefs integerForKey:@"inkIndex"]));
        NSInteger aquaOptions=[prefs integerForKey:@"aquariumOptions"];
        if(aquaOptions>=0 && aquaOptions<=UINT_MAX)_aquarium=AquaOptions::decode(unsigned(aquaOptions));
        _studioPlan=restoredStudioPlan([prefs objectForKey:studioPlanKey],&_hasPublishedStudio);
        id assignment=[prefs objectForKey:@"lastSystemScene"];
        if([assignment isKindOfClass:NSNumber.class])_lastSystemScene=assignment;
    }
    _speed=_testing?1:std::clamp<NSInteger>([prefs integerForKey:@"tempo"],0,2);
    _brightness=_testing?1:std::clamp<NSInteger>([prefs integerForKey:@"light"],0,2);
    _mode=restoredMode(int([prefs integerForKey:@"scene"]));
    if(!inLibrary(_mode))_mode=Mode::BlackHole;
    if(!_testing && int(_mode)!=[prefs integerForKey:@"scene"])[prefs setInteger:int(_mode) forKey:@"scene"];
    if(_testing || [NSProcessInfo.processInfo.arguments containsObject:@"--black-hole"])
        _mode=Mode::BlackHole;
    const double now=CACurrentMediaTime();
    if(_testing || !readPlaybackAnchor(_clock,[prefs objectForKey:@"playbackAnchor"],now,speeds[_speed]))
        _clock.rate(now,speeds[_speed]);
    _ink.speed(now,speeds[_speed]);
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
    for(NSString *name in @[NSWindowDidBecomeKeyNotification,NSWindowDidResignKeyNotification])
        [app addObserver:self selector:@selector(onEvent:) name:name object:nil];
    NSNotificationCenter *workspace=NSWorkspace.sharedWorkspace.notificationCenter;
    [workspace addObserver:self selector:@selector(onEvent:) name:NSWorkspaceScreensDidSleepNotification object:nil];
    [workspace addObserver:self selector:@selector(onEvent:) name:NSWorkspaceScreensDidWakeNotification object:nil];
    [workspace addObserver:self selector:@selector(onEvent:) name:NSWorkspaceActiveSpaceDidChangeNotification object:nil];
    [self rebuild];
    if(!_testing){
        // A login item can also be relaunched during a locked session.
        // Prime a still first. Unlock resumes the normal notification path.
        NSDictionary *session=CFBridgingRelease(CGSessionCopyCurrentDictionary());
        if([session[@"CGSSessionScreenIsLocked"] boolValue])
            [self changeSession:[NSNotification notificationWithName:@"com.apple.screenIsLocked" object:nil]];
    }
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
    [self item:BloomText(@"打开水族馆…",@"Open Aquarium…") action:@selector(showStudio:) tag:0 menu:main];
    [main addItemWithTitle:BloomText(@"关闭窗口",@"Close Window") action:@selector(performClose:) keyEquivalent:@"w"];
    [main addItem:NSMenuItem.separatorItem];
    [main addItemWithTitle:BloomText(@"隐藏 ASCII Bloom",@"Hide ASCII Bloom") action:@selector(hide:) keyEquivalent:@"h"];
    [main addItemWithTitle:BloomText(@"退出 ASCII Bloom",@"Quit ASCII Bloom") action:@selector(terminate:) keyEquivalent:@"q"];
    NSApp.mainMenu=bar;
}
- (void)syncPanel {
    BOOL native=[self allNative];
    _integration.title=native?BloomText(@"ASCII Bloom · 系统墙纸",@"ASCII Bloom · System Wallpaper"):BloomText(@"ASCII Bloom · 桌面模式",@"ASCII Bloom · Desktop");
    _artworks.state=!isAquarium(_mode)?NSControlStateValueOn:NSControlStateValueOff;
    _aquariums.state=isAquarium(_mode)?NSControlStateValueOn:NSControlStateValueOff;
    _print.hidden=!isPainting(_mode);
    _chapters.hidden=_mode!=Mode::Dragons;
    [_controls setDragonPanel:_dragonPanel];
    _inkButterfly.hidden=_mode!=Mode::Inkwell;
    _inkButterfly.state=_hideInkButterfly?NSControlStateValueOff:NSControlStateValueOn;
    [_controls setStudioPlan:_studioPlan];
    [_controls setDensity:_density.get(_mode) forMode:_mode];
    _print.title=_mode==Mode::Inkwell?BloomText(@"全卷定格",@"Freeze completed scroll"):_mode==Mode::Crane?BloomText(@"折光定格",@"Still light"):BloomText(@"原作定格 · 61.8034%",@"Freeze at 61.8034%");
    _aquariumActions.hidden=!isAquarium(_mode);
    _strains.hidden=_mode!=Mode::Arowana;
    _closeUp.hidden=_display.hidden=AquaOptions::bit(_mode)==0;
    _editAquarium.hidden=_mode!=Mode::Studio;
    _closeUp.title=closeUpTitle(_aquarium.close(_mode));
    _display.title=displayTitle(_mode);
    const BOOL reacts=AquaOptions::interactive(_mode,_studioPlan.habitat);
    _tap.hidden=_pointer.hidden=!reacts;
    _tap.enabled=reacts&&!_paused;
    _pointer.state=_aquarium.pointer?NSControlStateValueOn:NSControlStateValueOff;
    [_controls setHideInkButterfly:_hideInkButterfly];
    [_controls setWavePercent:_wavePercent];
    [_controls setAquarium:_aquarium cue:_aquaCue mode:_mode paused:_paused];
    [_controls updateMode:_mode speed:_speed light:_brightness paused:_paused native:native];
    [self syncStudioPreview];
}
- (void)prepareControls {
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
        _controls.goBack=^{ [owner showControls:nil]; };
        _controls.playhead=^double{
            Bloom *app=owner;
            return app?app->_clock.cursor(CACurrentMediaTime()):0.;
        };
        _controls.redrawStill=^{ [owner paint:YES]; };
    }
}
- (void)showControls:(id)sender {
    if(_testing)return;
    [self prepareControls];
    if(!_controls)return;
    if(_controls.isEditingTank){
        [_studio endPreview];
        [_controls showLibrary];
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
    [_studio endPreview];_studio=nil;
    _controls=nil; // release the preview renderer and its caches
    [self refresh];
}
- (void)syncStudioPreview {
    if(!_studio || !_controls.isEditingTank)return;
    [_studio setDesktopActive:_mode==Mode::Studio && _hasPublishedStudio];
    [_studio setPreviewDensity:_density.get(Mode::Studio) speed:_paused ? 0 : speeds[_speed] light:lights[_brightness]];
}
- (BOOL)applyPlan:(aquarium::Plan)plan density:(NSInteger)level {
    if(!aquarium::valid(plan) || level<0 || level>aquarium::studioMaxLevel(plan.habitat))return NO;
    _density.set(Mode::Studio,int(level));
    if(!_testing)[NSUserDefaults.standardUserDefaults setInteger:_density.bits forKey:@"sceneDensities"];
    return [self publishStudioPlan:plan];
}
- (void)showStudio:(id)sender {
    if(_testing)return;
    [self prepareControls];
    if(!_controls)return;
    if(!_studio) {
        _studio=[[BloomStudio alloc] initWithPlan:_hasPublishedStudio?_studioPlan:aquarium::emptyPlan(-1)];
        if(!_studio){[self showControls:nil];return;}
        __weak Bloom *owner=self;
        _studio.applyPlan=^(aquarium::Plan plan,NSInteger density){ [owner applyPlan:plan density:density]; };
        _studio.back=^{ [owner showControls:nil]; };
        _studio.playhead=^double{
            Bloom *app=owner;
            return app?app->_clock.cursor(CACurrentMediaTime()):0.;
        };
    }
    [_controls showEditor:_studio];
    if(_controls.miniaturized)[_controls deminiaturize:nil];
    [_controls makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [self syncStudioPreview];
    [_studio beginPreview];
    [self refresh];
}
- (BOOL)applicationShouldHandleReopen:(NSApplication *)sender hasVisibleWindows:(BOOL)flag {
    if(_controls.isEditingTank)[self showStudio:nil];
    else [self showControls:nil];
    return NO;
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
    _status.menu=[self makeStatusMenu];
}
- (NSMenu *)makeStatusMenu {
    NSMenu *menu=[NSMenu new];
    _menu=menu;
    _integration=[self item:BloomText(@"ASCII Bloom · 桌面模式",@"ASCII Bloom · Desktop") action:NULL tag:0 menu:menu];
    [self item:BloomText(@"打开控制窗口…",@"Show Controls…") action:@selector(showControls:) tag:0 menu:menu];
    [self item:BloomText(@"打开水族馆…",@"Open Aquarium…") action:@selector(showStudio:) tag:0 menu:menu];
    [self item:BloomText(@"打开系统墙纸设置…",@"Wallpaper Settings…") action:@selector(openSettings:) tag:0 menu:menu];
    [menu addItem:NSMenuItem.separatorItem];
    _artworks=[self item:BloomText(@"作品",@"Artworks") action:NULL tag:0 menu:menu];
    _artworks.submenu=[NSMenu new];
    for(Mode mode:libraryOrder)if(!isAquarium(mode)){
        NSString *title=mode==Mode::BlackHole?BloomText(@"黑洞 · 灰阶",@"Orbit · Grayscale"):titleForScene(mode);
        [self item:title action:@selector(change:) tag:choiceTag(Choice::Scene,int(mode)) menu:_artworks.submenu];
    }
    _aquariums=[self item:BloomText(@"水族馆",@"Aquariums") action:NULL tag:0 menu:menu];
    _aquariums.submenu=[NSMenu new];
    NSArray *tanks=aquariumTitles();
    for(NSUInteger i=0;i<tanks.count;i++) {
        NSInteger scene=int(Mode::Amber)+i;
        NSString *title=scene==int(Mode::Studio)?[tanks[i] stringByAppendingString:@"…"]:tanks[i];
        [self item:title action:@selector(change:) tag:choiceTag(Choice::Scene,scene) menu:_aquariums.submenu];
    }
    [_aquariums.submenu addItem:NSMenuItem.separatorItem];
    [self item:BloomText(@"播放已保存的鱼缸",@"Play Saved Aquarium") action:@selector(playSavedAquarium:) tag:0 menu:_aquariums.submenu];

    _chapters=[self item:BloomText(@"九龙图取景",@"Choose a Chapter") action:NULL tag:0 menu:menu];
    _chapters.submenu=[NSMenu new];
    NSArray *titlesByChapter=chapterTitles();
    for(int j=0;j<dragonCount;j++)
        [self item:titlesByChapter[j] action:@selector(change:) tag:choiceTag(Choice::Chapter,1+j) menu:_chapters.submenu];
    _inkButterfly=[self item:BloomText(@"显示墨蝶",@"Show butterfly") action:@selector(toggleButterfly:) tag:0 menu:menu];
    _aquariumActions=[self item:BloomText(@"水族互动",@"Aquarium Controls") action:NULL tag:0 menu:menu];
    _aquariumActions.submenu=[NSMenu new];
    NSMenu *tank=_aquariumActions.submenu;
    _strains=[self item:BloomText(@"龙鱼品种",@"Arowana Variety") action:NULL tag:0 menu:tank];
    _strains.submenu=[NSMenu new];
    NSArray *varieties=strainTitles();
    for(NSUInteger i=0;i<varieties.count;i++)
        [self item:varieties[i] action:@selector(change:) tag:choiceTag(Choice::Strain,i) menu:_strains.submenu];
    _closeUp=[self item:closeUpTitle(NO) action:@selector(change:) tag:aquariumTag(AquariumAction::CloseUp) menu:tank];
    _display=[self item:displayTitle(_mode) action:@selector(change:) tag:aquariumTag(AquariumAction::Show) menu:tank];
    _tap=[self item:BloomText(@"轻敲缸壁",@"Tap Glass") action:@selector(change:) tag:aquariumTag(AquariumAction::Tap) menu:tank];
    _pointer=[self item:BloomText(@"鼠标引鱼",@"Follow Pointer on Desktop") action:@selector(change:) tag:aquariumTag(AquariumAction::Pointer) menu:tank];
    _editAquarium=[self item:editAquariumTitle() action:@selector(change:) tag:aquariumTag(AquariumAction::Edit) menu:tank];

    NSMenuItem *density=[self item:BloomText(@"字符密度",@"Character Density") action:NULL tag:0 menu:menu];
    density.submenu=[NSMenu new];
    NSArray *densities=densityLabels(Mode::Studio);
    for(NSUInteger j=0;j<densities.count;j++){
        NSMenuItem *item=[self item:densities[j] action:@selector(change:) tag:choiceTag(Choice::Density,j) menu:density.submenu];
        item.hidden=j>=4;
    }
    [menu addItem:NSMenuItem.separatorItem];
    NSArray *titles=@[BloomText(@"播放速度",@"Playback Speed"),BloomText(@"画面亮度",@"Brightness")];
    NSArray *choices=@[@[BloomText(@"舒缓   0.5×",@"Slow   0.5×"),BloomText(@"标准   1×",@"Normal   1×"),BloomText(@"轻快   1.5×",@"Fast   1.5×")],@[BloomText(@"柔和",@"Soft"),BloomText(@"标准",@"Normal"),BloomText(@"明亮",@"Bright")]];
    for (int i=0;i<2;i++) {
        NSMenuItem *group=[self item:titles[i] action:NULL tag:0 menu:menu];
        group.submenu=[NSMenu new];
        for(int j=0;j<3;j++)
            [self item:choices[i][j] action:@selector(change:) tag:choiceTag(i==0?Choice::Speed:Choice::Light,j) menu:group.submenu];
    }
    _print=[self item:BloomText(@"原作定格 · 61.8034%",@"Freeze at 61.8034%") action:@selector(freezePrint:) tag:0 menu:menu];
    _pause=[self item:BloomText(@"暂停动画",@"Pause") action:@selector(toggle:) tag:0 menu:menu];
    [menu addItem:NSMenuItem.separatorItem];
    _exit=[self item:BloomText(@"退出并恢复原墙纸",@"Quit and Restore Wallpaper") action:@selector(quit:) tag:0 menu:menu];
    _exit.keyEquivalent=@"q";
    [self syncChecks:menu];
    [self syncPanel];
    return menu;
}
- (BOOL)validateMenuItem:(NSMenuItem *)item {
    if(item.action==@selector(playSavedAquarium:))return _hasPublishedStudio;
    if(item==_tap || item==_pointer)
        return AquaOptions::interactive(_mode,_studioPlan.habitat) && (item!=_tap||!_paused);
    return YES;
}
- (void)syncChecks:(NSMenu *)menu {
    for(NSMenuItem *item in menu.itemArray) {
        if(item.submenu) [self syncChecks:item.submenu];
        NSInteger selected=0, index=item.tag%choiceStride;
        switch(Choice(item.tag/choiceStride)){
            case Choice::Scene: selected=int(_mode); break;
            case Choice::Speed: selected=_speed; break;
            case Choice::Light: selected=_brightness; break;
            case Choice::Density: {
                NSArray *labels=densityLabels(_mode);
                item.hidden=index>=NSInteger(labels.count);
                if(item.hidden)continue;
                item.title=labels[index];selected=_density.get(_mode);break;
            }
            case Choice::Chapter: selected=_dragonPanel; break;
            case Choice::Strain: selected=_aquarium.strain; break;
            default: continue;
        }
        item.state=index==selected?NSControlStateValueOn:NSControlStateValueOff;
    }
}
- (void)selectScene:(Mode)mode {
    if(mode==_mode)return;
    [self leaveAquarium];
    _aquaCue={};
    _mode=mode;
    if(isNocturne(mode)){
        _nights.seek(mode,_clock.cursor(CACurrentMediaTime()),0);
        if(!_testing)[NSUserDefaults.standardUserDefaults setObject:_nights.record() forKey:nightOffsetsKey];
    }
}
- (void)playSavedAquarium:(id)sender {
    if(!_hasPublishedStudio)return;
    [self selectScene:Mode::Studio];
    if(!_testing)[NSUserDefaults.standardUserDefaults setInteger:int(_mode) forKey:@"scene"];
    [self updateDisplayedPlayback];
}
- (BOOL)publishStudioPlan:(aquarium::Plan)plan {
    const std::string encoded=aquarium::encode(plan);
    if(encoded.empty())return NO;
    if(_studioPlan!=plan) {
        [self leaveAquarium];
        _aquaCue={};
    }
    _studioPlan=plan;
    _hasPublishedStudio=true;
    if(!_testing)[NSUserDefaults.standardUserDefaults setObject:@(encoded.c_str()) forKey:studioPlanKey];
    [self playSavedAquarium:nil];
    return YES;
}
- (void)rememberAquariumOptions {
    if(!_testing)[NSUserDefaults.standardUserDefaults setInteger:_aquarium.packed() forKey:@"aquariumOptions"];
}
- (void)performAquariumAction:(AquariumAction)action {
    if(!isAquarium(_mode))return;
    switch(action){
        case AquariumAction::CloseUp:
            if(!AquaOptions::bit(_mode))return;
            _aquarium.setClose(_mode,!_aquarium.close(_mode));
            [self leaveAquarium];
            break;
        case AquariumAction::Show:
            if(!AquaOptions::bit(_mode))return;
            _aquarium.setClose(_mode,false);
            [self leaveAquarium];
            _aquaCue.trigger(_mode,true,_clock.cursor(CACurrentMediaTime()));
            break;
        case AquariumAction::Tap:
            if(_paused || !AquaOptions::interactive(_mode,_studioPlan.habitat))return;
            _aquaCue.trigger(_mode,false,_clock.cursor(CACurrentMediaTime()));
            break;
        case AquariumAction::Pointer:
            if(!AquaOptions::interactive(_mode,_studioPlan.habitat))return;
            _aquarium.pointer=!_aquarium.pointer;
            [self leaveAquarium];
            break;
        case AquariumAction::Edit:
            if(_mode==Mode::Studio)[self showStudio:nil];
            return;
        default: return;
    }
    if(action!=AquariumAction::Tap)[self rememberAquariumOptions];
    if(action==AquariumAction::Show && _paused)[self toggle:nil];
    else { [self syncPanel]; [self pushPlayback]; }
    [self paint:YES];
}
- (void)change:(NSMenuItem *)item {
    NSInteger index=item.tag%choiceStride;
    switch(Choice(item.tag/choiceStride)) {
        case Choice::Scene:
            if(!inLibrary(Mode(index)))return;
            if(index==int(Mode::Studio)) {
                [self syncPanel];
                [self showStudio:nil];
                return;
            }
            [self selectScene:Mode(index)];
            break;
        case Choice::Moment:
            if(!isNocturne(_mode) || index<0 || index>=3)return;
            _nights.seek(_mode,_clock.cursor(CACurrentMediaTime()),int(index));
            if(!_testing)[NSUserDefaults.standardUserDefaults setObject:_nights.record() forKey:nightOffsetsKey];
            [self pushPlayback];
            [self paint:YES];
            return;
        case Choice::Speed: _speed=std::clamp<NSInteger>(index,0,2); break;
        case Choice::Light: _brightness=std::clamp<NSInteger>(index,0,2); break;
        case Choice::Density:
            if(index<0||index>=NSInteger(densityLabels(_mode).count))return;
            if(!_testing && _mode==Mode::Studio && _hasPublishedStudio){
                if(_studio)[_studio adoptDensity:index forPublishedPlan:_studioPlan];
                else [BloomStudio adjustSavedDensity:index previous:_density.get(_mode) plan:_studioPlan];
            }
            _density.set(_mode,int(index));break;
        case Choice::Chapter: _dragonPanel=scroll::select(int(index)); break;
        case Choice::Strain:
            if(_mode!=Mode::Arowana || index<0 || index>=3)return;
            _aquarium.strain=int(index);
            [self rememberAquariumOptions];
            break;
        case Choice::Aquarium: [self performAquariumAction:AquariumAction(index)]; return;
        default: return;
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
    [self updateDisplayedPlayback];
}
- (void)updateDisplayedPlayback {
    [self pushPlayback];
    [self syncChecks:_menu];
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
    double delay=readyReplyInterval-(CACurrentMediaTime()-_lastPush);
    if(!_receivedProviderReady || delay<=0){
        _receivedProviderReady=YES;
        [self pushPlayback];
    } else if(!_readyReply) {
        _readyReply=[NSTimer timerWithTimeInterval:delay target:self selector:@selector(sendReadyReply:) userInfo:nil repeats:NO];
        [NSRunLoop.mainRunLoop addTimer:_readyReply forMode:NSRunLoopCommonModes];
    }
}
- (void)sendReadyReply:(NSTimer *)timer { [self pushPlayback]; }
- (void)postPlaybackValues:(NSString *)values {
    if(!_paused && !_testing)savePlaybackAnchor(NSUserDefaults.standardUserDefaults,_clock.cursor(_lastPush),_lastPush,speeds[_speed]);
    [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"local.asciibloom.wallpaper.transport"
        object:values userInfo:@{nightOffsetsKey:_nights.record()} deliverImmediately:YES];
}
- (void)pushPlayback {
    [_readyReply invalidate]; _readyReply=nil;
    if(_testing) return;
    double now=CACurrentMediaTime(); _lastPush=now;
    NSString *values=[NSString stringWithFormat:@"%.9f,%.9f,%.2f,%.2f,%ld,%ld,%llu,%d,%ld,%u,%d,%.9f,%.9f",
        _clock.cursor(now),now,_paused?0.:double(speeds[_speed]),double(lights[_brightness]),(long)_wavePercent,
        (long)_density.inkColumns(),_density.bits,int(_hideInkButterfly),(long)_dragonPanel,
        _aquarium.packed(),_aquaCue.scene,_aquaCue.show,_aquaCue.knock];
    const std::string plan=aquarium::encode(_studioPlan);
    if(!plan.empty())values=[values stringByAppendingFormat:@",%s",plan.c_str()];
    [self postPlaybackValues:values];
}
- (void)resumeProviderBeforeExit {
    if(!_paused)return;
    _paused=NO;
    _clock.rate(CACurrentMediaTime(),speeds[_speed]);
    [self pushPlayback];
}
// The system store records intent. A relaunched app can cause macOS to
// invalidate the extension without changing that store. Verify live frames
// independently on each display, even when the settings file is unchanged.
- (void)providerLive:(NSNotification *)note {
    if(!_native || ![note.object isKindOfClass:NSString.class] || [note.object length]>192)return;
    unsigned display; int scene,used=0; double stamp;
    const char *message=[note.object UTF8String];
    if(!message || sscanf(message,"%u,%d,%lf%n",&display,&scene,&stamp,&used)!=3 ||
       scene!=int(_providerScene) || !std::isfinite(stamp) || fabs(CACurrentMediaTime()-stamp)>1)return;
    if(_providerScene==Mode::Studio){
        // A live, older extension might still be showing the last tank. Do
        // not hide the newly drawn desktop until the actual frame agrees.
        auto suffix=","+std::to_string(_density.get(Mode::Studio))+","+aquarium::encode(_studioPlan);
        if(used<=0 || size_t(used)+suffix.size()!=[note.object lengthOfBytesUsingEncoding:NSUTF8StringEncoding] ||
           suffix!=message+used)return;
    }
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
    if(!_testing){
        // Suppress only the provider's covered desktop. The native Lock
        // Screen, picker and other displays retain their own presentation.
        NSMutableArray *covered=[NSMutableArray array];
        if(_mode!=_providerScene)for(DesktopWindow *window in _windows)
            if(window.displayNumber && window.isVisible && window.drawnMode==_mode)
                [covered addObject:window.displayNumber];
        [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"local.asciibloom.wallpaper.probe"
            object:nil userInfo:covered.count?@{@"covered":covered}:nil deliverImmediately:YES];
    }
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
    _storeDate=modified;
    NSArray *choices=doc[@"AllSpacesAndDisplays"][@"Desktop"][@"Content"][@"Choices"];
    BOOL selected=NO;
    Mode chosen=Mode::BlackHole;
    for(NSDictionary *choice in choices) {
        if(![choice[@"Provider"] isEqual:@"local.asciibloom.wallpaper.orbit"]) continue;
        selected=YES;
        NSData *data=choice[@"Configuration"];
        if([data isKindOfClass:NSData.class]) for(const auto &spec:catalog) {
            if(inLibrary(spec.mode) && spec.poster && [data isEqual:[@(spec.id) dataUsingEncoding:NSUTF8StringEncoding]])
                chosen=spec.mode;
        }
    }
    [self observeSystemScene:chosen selected:selected];
}
- (void)observeSystemScene:(Mode)chosen selected:(BOOL)selected {
    NSNumber *assignment=@(selected?int(chosen):0);
    // Keep an app-only choice when the system still has the same assignment,
    // even if macOS rewrote the store or the controller has since restarted.
    if(![_lastSystemScene isEqual:assignment]){
        if(selected){
            [self selectScene:chosen];
            if(!_testing)[NSUserDefaults.standardUserDefaults setInteger:int(chosen) forKey:@"scene"];
            [self syncChecks:_menu];
        }
        _lastSystemScene=assignment;
        if(!_testing)[NSUserDefaults.standardUserDefaults setObject:assignment forKey:@"lastSystemScene"];
    }
    if(selected==_native && (!selected || chosen==_providerScene))return;
    [_liveDisplays removeAllObjects];
    _providerScene=chosen;
    _native=selected;
    [self syncPanel];
    _exit.title=selected?BloomText(@"退出菜单栏，保留系统墙纸",@"Quit and Keep System Wallpaper"):BloomText(@"退出并恢复原墙纸",@"Quit and Restore Wallpaper");
    [self pushPlayback];
    [self probeDesktop];
    [self reconcileWindows];
    [self paint:YES];
}
- (void)reconcileWindows {
    if(_pointerWindow && [self nativeFor:_pointerWindow])[self leaveAquarium];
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
    if(isAquarium(_mode)){
        [self refresh];
        if(!away)[self paint:YES];
    }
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
    [self leaveAquarium];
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
    BOOL tank=isAquarium(_mode);
    if(_asleep || (tank && _ink.locked())) return;
    double now=CACurrentMediaTime(), mediaTime=_clock.cursor(now);
    float instant=tank?float(mediaTime):_clock.frame(now,scenePeriod(_mode)).seconds;
    if(isNocturne(_mode))instant=_nights.seconds(_mode,mediaTime);
    ink::Frame inkFrame{};
    if(_mode==Mode::Inkwell){
        inkFrame=_ink.frame(now);
        instant=inkFrame.pen;
        [_controls setInkFrame:inkFrame];
    }
    if(force || [self controlsPreviewActive])[_controls renderTime:instant aquariumTime:mediaTime];
    for(NSWindow *window in _windows) {
        if([self nativeFor:window])continue;
        if(!force && !(window.occlusionState & NSWindowOcclusionStateVisible)) continue;
        Canvas *view=(Canvas *)window.contentView;
        id<CAMetalDrawable> drawable=[(CAMetalLayer *)view.layer nextDrawable];
        if(_mode==Mode::Starry){
            auto event=_visitor.frame(now);
            event.skyRate=speeds[_speed]; view.renderer.visitor=event;
        }
        if(_mode==Mode::BlackHole){
            Atmosphere look;
            look.trip=_flight.frame(now);
            view.renderer.atmosphere=look;
        }
        view.renderer.dragonPanel=_dragonPanel;
        view.renderer.inkFrame=inkFrame;
        view.renderer.hideInkButterfly=_hideInkButterfly;
        if(tank){
            view.renderer.aquarium=_aquarium;
            view.renderer.aquariumCue=_aquaCue;
            view.renderer.aquariumTime=mediaTime;
        }
        if(_mode==Mode::Studio)view.renderer.studioPlan=_studioPlan;
        [view.renderer setDensity:_density.get(_mode) forMode:_mode]; view.renderer.wavePercent=_wavePercent;
        if(drawable && [view.renderer renderTo:drawable.texture drawable:drawable time:instant
                                       mode:_mode brightness:lights[_brightness]]){
            ((DesktopWindow*)window).drawnMode=_mode;
            if(force){
                os_log(OS_LOG_DEFAULT,"ASCII Bloom: app desktop drew scene=%d at %.2f",int(_mode),instant);
                if(_mode==Mode::Studio)os_log(OS_LOG_DEFAULT,
                    "ASCII Bloom: tank=%d resident=%d columns=%d pixels=%dx%d",
                    _studioPlan.habitat,aquarium::bettaIn(_studioPlan),Density::aquariumColumns(_density.get(_mode)),
                    int(drawable.texture.width),int(drawable.texture.height));
            }
        }
    }
}
- (void)leaveAquarium {
    Canvas *view=(Canvas *)_pointerWindow.contentView;
    [view.renderer leaveAquarium];
    _pointerWindow=nil;
    _priorPointer=NSZeroPoint;
    _draftPointer.clear();
}
- (BOOL)visibleFallback:(DesktopWindow *)window {
    return window.isVisible && (window.occlusionState & NSWindowOcclusionStateVisible) && ![self nativeFor:window];
}
- (BOOL)hasVisibleFallback {
    for(DesktopWindow *window in _windows)if([self visibleFallback:window])return YES;
    return NO;
}
- (void)updateAquariumPointer:(double)dt {
    if(!_aquarium.pointer || !AquaOptions::interactive(_mode,_studioPlan.habitat) ||
       _aquarium.close(_mode) || _paused || _asleep || _ink.locked() ||
       ![self hasVisibleFallback] || !isUnlockedConsole()){
        [self leaveAquarium];
        return;
    }
    // Desktop windows remain click-through. The preview and other controls
    // do not receive pointer samples for the aquarium.
    NSPoint point=NSEvent.mouseLocation;
    if(_controls.isVisible && !_controls.miniaturized && NSPointInRect(point,_controls.frame)){
        [self leaveAquarium];
        return;
    }
    for(DesktopWindow *window in _windows){
        if(![self visibleFallback:window] || !NSPointInRect(point,window.screen.visibleFrame))continue;
        BOOL entered=window!=_pointerWindow;
        if(_mode!=Mode::Studio && !entered && NSEqualPoints(point,_priorPointer))return;
        if(entered)[self leaveAquarium];
        NSRect frame=window.frame;
        double speed=entered?0.:hypot(point.x-_priorPointer.x,point.y-_priorPointer.y)/
                                 (frame.size.height*std::max(.01,dt));
        CGPoint uv=CGPointMake((point.x-frame.origin.x)/frame.size.width,
                               (NSMaxY(frame)-point.y)/frame.size.height);
        Canvas *view=(Canvas *)window.contentView;
        if(_mode==Mode::Studio){
            _draftPointer.observe(uv.x,uv.y);
            if(_draftPointer.sample(CACurrentMediaTime(),frame.size.width/frame.size.height))
                [view.renderer aquariumPointer:uv speed:_draftPointer.speed];
        }else [view.renderer aquariumPointer:uv speed:speed];
        _pointerWindow=window;
        _priorPointer=point;
        return;
    }
    [self leaveAquarium];
}
- (void)tick:(NSTimer *)timer {
    double now=CACurrentMediaTime();
    double elapsed=now-_lastTick;
    _lastTick=now;
    if(_aquarium.pointer)[self updateAquariumPointer:elapsed];
    if(_cadence.due(now,_mode,speeds[_speed],!_visitor.locked(),_visitor))
        [self paint:NO];
}
// The library and the editor share one window. Only its current page
// animates. Resuming either page samples the common media clock.
- (BOOL)controlsPreviewActive {
    return (!_studio || !_controls.isEditingTank) && _controls.isKeyWindow && _controls.isVisible && !_controls.miniaturized &&
        (_controls.occlusionState & NSWindowOcclusionStateVisible);
}
- (void)refresh {
    BOOL previewVisible=[self controlsPreviewActive];
    BOOL visible=previewVisible || [self hasVisibleFallback];
    if(!visible || _paused || _asleep || (isAquarium(_mode) && _ink.locked())) {
        [_timer invalidate]; _timer=nil;
        [self leaveAquarium];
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
    [self resumeProviderBeforeExit];
    if(_native && !_testing)[NSDistributedNotificationCenter.defaultCenter
        postNotificationName:@"local.asciibloom.wallpaper.probe" object:nil userInfo:nil deliverImmediately:YES];
    [_controls orderOut:nil];
    [_studio endPreview];
    [_timer invalidate]; _timer=nil;
    [_poll invalidate]; _poll=nil;
    [_readyReply invalidate]; _readyReply=nil;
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
    auto sceneItem=[&](Mode mode){
        NSMenu *group=(isAquarium(mode)?_aquariums:_artworks).submenu;
        return [group itemWithTag:choiceTag(Choice::Scene,int(mode))];
    };
    if(_mode!=Mode::BlackHole || sceneItem(Mode::BlackHole).state!=NSControlStateValueOn) _testFailures++;
    for(auto mode:libraryOrder) {
        const auto &spec=sceneSpec(mode);
        NSMenuItem *item=sceneItem(spec.mode);
        // The smoke run deliberately ignores saved settings. Exercise the
        // empty-library guard before publishing its in-memory test tank.
        if(spec.mode==Mode::Studio){
            Mode previous=_mode;
            [self playSavedAquarium:nil];
            if(_mode!=previous || ![self publishStudioPlan:aquarium::recommended(7)])_testFailures++;
        }
        else [self change:item];
        if(_mode!=spec.mode || item.state!=NSControlStateValueOn || _speed!=1 || _brightness!=1){
            NSLog(@"Scene command failed: %s, active=%d",spec.id,int(_mode));
            _testFailures++;
        }
        for(DesktopWindow *window in _windows)if(window.drawnMode!=spec.mode){
            NSLog(@"Desktop did not draw %s",spec.id);
            _testFailures++;
        }
        if(isNocturne(spec.mode)){
            for(int i=0;i<3;i++){
                NSMenuItem *play=[NSMenuItem new];play.tag=choiceTag(Choice::Moment,i);
                [self change:play];
                double clock=_clock.cursor(CACurrentMediaTime());
                auto moment=nightMoments[nightIndex(spec.mode)][i];
                if(!_paused || fabs(_nights.seconds(spec.mode,clock)-moment.time)>.0001)_testFailures++;
            }
        }
    }
    for(int chapter:{1,9,defaultDragon}){
        [self change:sceneItem(Mode::Dragons)];
        [self change:[_chapters.submenu itemWithTag:choiceTag(Choice::Chapter,chapter)]];
        if(_dragonPanel!=chapter || _chapters.hidden)_testFailures++;
        [self freezePrint:nil];
        if(fabs(_clock.frame(CACurrentMediaTime(),dragonPeriod).seconds-stillSecond(_mode))>.0001)_testFailures++;
    }
    [self change:sceneItem(Mode::Inkwell)];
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
    NSLog(@"Fourteen scenes, chapter selection, pause/resume and simulated display sleep/wake, total frames %lu, failures %d",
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
