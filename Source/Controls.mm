#import "Controls.h"
#include "Catalog.hpp"
#import <ServiceManagement/ServiceManagement.h>
#import <QuartzCore/QuartzCore.h>

static NSTextField *textField(NSView *parent, NSString *s, NSRect frame, CGFloat size, BOOL secondary=NO) {
    NSTextField *label=[NSTextField labelWithString:s];
    label.frame=frame;
    label.font=[NSFont systemFontOfSize:size weight:secondary?NSFontWeightRegular:NSFontWeightMedium];
    label.textColor=secondary ? NSColor.secondaryLabelColor : NSColor.labelColor;
    [parent addSubview:label];
    return label;
}
static void divider(NSView *parent, CGFloat y) {
    NSBox *rule=[[NSBox alloc] initWithFrame:NSMakeRect(24,y,656,1)];
    rule.boxType=NSBoxSeparator; [parent addSubview:rule];
}
static NSButton *actionButton(NSView *parent, NSString *title, NSRect frame, id target, SEL action){
    NSButton *button=[NSButton buttonWithTitle:title target:target action:action];
    button.frame=frame; button.bezelStyle=NSBezelStyleRounded;
    button.font=[NSFont systemFontOfSize:13];
    [parent addSubview:button]; return button;
}
@implementation BloomControls {
    CAMetalLayer *_surface;
    Renderer *_renderer;
    NSSegmentedControl *_scene,*_speed,*_light,*_density;
    NSTextField *_densityTitle;
    NSTextField *_description,*_loginHint;
    NSButton *_pause,*_print,*_inkButterfly;
    NSSlider *_swellSlider;
    NSPopUpButton *_chapter;
    NSTextField *_amplitude;
    NSSwitch *_login;
    Mode _mode;
    float _intensity;
}
- (instancetype)init {
    if(!(self=[super initWithContentRect:NSMakeRect(0,0,704,564)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable
        backing:NSBackingStoreBuffered defer:NO])) return nil;
    self.title=@"ASCII Bloom"; self.releasedWhenClosed=NO; self.restorable=NO;
    self.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.backgroundColor=[NSColor colorWithSRGBRed:.105 green:.105 blue:.103 alpha:1];
    self.titlebarAppearsTransparent=YES;
    NSView *body=self.contentView;
    NSView *stage=[[NSView alloc] initWithFrame:NSMakeRect(0,302,704,262)];
    stage.wantsLayer=YES; [body addSubview:stage];
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    _surface=[CAMetalLayer layer]; _surface.device=device;
    _surface.pixelFormat=MTLPixelFormatBGRA8Unorm; _surface.opaque=YES;
    _surface.frame=stage.bounds; _surface.contentsScale=2;
    _surface.drawableSize=CGSizeMake(1408,524);
    [stage.layer addSublayer:_surface];
    stage.accessibilityLabel=BloomText(@"墙纸实时预览",@"Live wallpaper preview");
    _renderer=[[Renderer alloc] initWithDevice:device shader:[NSBundle.mainBundle pathForResource:@"Ink" ofType:@"metal"]];
    if(!_renderer) return nil;

    _scene=[self segments:@[BloomText(@"黑洞",@"Orbit"),BloomText(@"神奈川",@"Wave"),BloomText(@"星月夜",@"Starry"),BloomText(@"日出",@"Sunrise"),BloomText(@"中秋帖",@"Ink"),BloomText(@"九龙图",@"Dragons"),BloomText(@"纸鹤",@"Crane")]
                 rect:NSMakeRect(21,258,662,30) name:BloomText(@"动画场景",@"Scene")];
    _print=actionButton(body,BloomText(@"原作定格",@"Print frame"),NSMakeRect(451,215,116,34),self,@selector(freeze:));
    _print.toolTip=BloomText(@"定格在这一轮的 61.8034%",@"Freeze at 61.8034% of the cycle");
    _pause=actionButton(body,@"",NSMakeRect(570,215,113,34),self,@selector(toggle:));
    _description=textField(body,@"",NSMakeRect(25,222,415,20),13,YES);
    _inkButterfly=[NSButton checkboxWithTitle:BloomText(@"显示墨蝶",@"Show butterfly") target:self action:@selector(toggleButterfly:)];
    _inkButterfly.frame=NSMakeRect(288,221,154,22);
    [body addSubview:_inkButterfly];
    _chapter=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(249,218,194,28) pullsDown:NO];
    [_chapter addItemsWithTitles:chapterTitles()];
    _chapter.target=self;_chapter.action=@selector(pickChapter:);
    _chapter.accessibilityLabel=BloomText(@"九龙图取景",@"Nine Dragons chapter");
    [body addSubview:_chapter];
    _amplitude=textField(body,@"",NSMakeRect(193,222,111,20),12);
    _swellSlider=[NSSlider sliderWithValue:defaultWavePercent minValue:0 maxValue:100 target:self action:@selector(adjust:)];
    _swellSlider.frame=NSMakeRect(303,220,134,22);
    _swellSlider.continuous=YES;
    _swellSlider.accessibilityLabel=BloomText(@"主浪摆幅",@"Wave amplitude");
    _swellSlider.toolTip=BloomText(@"0% 固定主浪，100% 恢复初版摆幅。水纹独立流动。",@"0% holds the crest still. 100% restores the full sweep. Currents keep flowing.");
    [body addSubview:_swellSlider];
    divider(body,212);
    NSString *densityTitle=BloomText(@"字符密度",@"Density");
    _densityTitle=textField(body,densityTitle,NSMakeRect(25,176,115,20),13);
    _density=[self segments:densityLabels(Mode::Starry) rect:NSMakeRect(142,171,540,30) name:densityTitle];
    _density.toolTip=BloomText(@"单独保存这幅作品的字符密度。",@"Saved separately for each wallpaper.");
    divider(body,158);
    textField(body,BloomText(@"播放速度",@"Speed"),NSMakeRect(25,126,110,20),13);
    textField(body,BloomText(@"画面亮度",@"Brightness"),NSMakeRect(365,126,105,20),13);
    _speed=[self segments:@[@"0.5×",@"1×",@"1.5×"] rect:NSMakeRect(104,122,219,29) name:BloomText(@"播放速度",@"Speed")];
    _light=[self segments:@[BloomText(@"柔和",@"Soft"),BloomText(@"标准",@"Normal"),BloomText(@"明亮",@"Bright")]
                 rect:NSMakeRect(456,122,227,29) name:BloomText(@"画面亮度",@"Brightness")];
    divider(body,100);
    NSString *loginTitle=BloomText(@"登录时启动",@"Open at login");
    textField(body,loginTitle,NSMakeRect(25,60,146,21),14);
    _login=[[NSSwitch alloc] initWithFrame:NSMakeRect(164,59,40,24)];
    _login.target=self; _login.action=@selector(setLogin:); _login.accessibilityLabel=loginTitle;
    [body addSubview:_login];
    _loginHint=textField(body,@"",NSMakeRect(25,28,452,22),12,YES);
    actionButton(body,BloomText(@"系统墙纸设置…",@"Wallpaper settings…"),NSMakeRect(486,37,198,36),self,@selector(openSettings:));
    [self updateLogin];
    [self center];
    return self;
}
- (NSSegmentedControl *)segments:(NSArray *)titles rect:(NSRect)frame name:(NSString *)name {
    NSSegmentedControl *control=[NSSegmentedControl segmentedControlWithLabels:titles trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(select:)];
    control.frame=frame; control.segmentDistribution=NSSegmentDistributionFillEqually;
    control.accessibilityLabel=name;
    [self.contentView addSubview:control]; return control;
}
- (void)select:(NSSegmentedControl *)control {
    NSInteger index=control.selectedSegment;
    if(index<0 || index>=control.segmentCount) return;
    if(self.choose) self.choose(control==_scene?10+int(catalog[index].mode):(control==_speed?20:control==_density?40:30)+index);
}
- (void)setInkFrame:(ink::Frame)frame { _renderer.inkFrame=frame; }
- (void)setHideInkButterfly:(BOOL)hidden {
    _renderer.hideInkButterfly=hidden;
    _inkButterfly.state=hidden?NSControlStateValueOff:NSControlStateValueOn;
}
- (void)setDensity:(NSInteger)value forMode:(Mode)mode {
    [_renderer setDensity:value forMode:mode];
    _densityTitle.stringValue=(mode==Mode::Inkwell||mode==Mode::BlackHole||isPaper(mode))?BloomText(@"密度（列）",@"Density (cols)") : BloomText(@"字符密度",@"Density");
    NSArray *labels=densityLabels(mode);
    for(int i=0;i<4;i++)[_density setLabel:labels[i] forSegment:i];
    _density.selectedSegment=value;
}
- (void)setDragonPanel:(NSInteger)value {
    _renderer.dragonPanel=value;
    [_chapter selectItemAtIndex:value-1];
}
- (void)pickChapter:(NSPopUpButton *)sender {
    if(self.choose && sender.indexOfSelectedItem>=0)self.choose(51+sender.indexOfSelectedItem);
}
- (void)setWavePercent:(NSInteger)value {
    _renderer.wavePercent=value;
    if(_swellSlider.integerValue!=value)_swellSlider.integerValue=value;
    _amplitude.stringValue=[NSString stringWithFormat:@"%@  %ld%%",BloomText(@"主浪摆幅",@"Amplitude"),(long)value];
}
- (void)adjust:(NSSlider *)sender {
    if(self.swell)self.swell(sender.integerValue);
}
- (void)freeze:(id)sender { if(self.freezePrint)self.freezePrint(); }
- (void)toggleButterfly:(id)sender { if(self.toggleInkButterfly)self.toggleInkButterfly(); }
- (void)toggle:(id)sender { if(self.playPause) self.playPause(); }
- (void)openSettings:(id)sender { if(self.settings) self.settings(); }
- (void)updateLogin {
    SMAppServiceStatus state=SMAppService.mainAppService.status;
    _login.state=(state==SMAppServiceStatusEnabled)?NSControlStateValueOn:NSControlStateValueOff;
    _loginHint.stringValue=state==SMAppServiceStatusRequiresApproval ?
        BloomText(@"需要在系统设置中允许。点开关查看登录项。",@"Approval needed. Click the switch to review Login Items.") :
        BloomText(@"登录后在后台运行。关闭窗口不会停止动画。",@"Runs in the background. Closing this window keeps playback going.");
}
- (void)setLogin:(NSSwitch *)sender {
    SMAppService *service=SMAppService.mainAppService;
    if(service.status==SMAppServiceStatusRequiresApproval) {
        [SMAppService openSystemSettingsLoginItems]; [self updateLogin]; return;
    }
    NSError *error=nil;
    BOOL enable=sender.state==NSControlStateValueOn;
    BOOL ok=enable?[service registerAndReturnError:&error]:[service unregisterAndReturnError:&error];
    [self updateLogin];
    if(service.status==SMAppServiceStatusRequiresApproval) [SMAppService openSystemSettingsLoginItems];
    else if(!ok && error) [[NSAlert alertWithError:error] beginSheetModalForWindow:self completionHandler:nil];
}
- (void)updateMode:(Mode)mode speed:(NSInteger)speed light:(NSInteger)light paused:(BOOL)paused native:(BOOL)native {
    _mode=mode;
    BOOL wave=mode==Mode::Kanagawa;
    BOOL ink=mode==Mode::Inkwell;
    _print.hidden=!isPainting(mode);
    _print.title=ink?BloomText(@"全卷定格",@"Full scroll"):mode==Mode::Crane?BloomText(@"折光定格",@"Still light"):BloomText(@"原作定格",@"Print frame");
    _print.toolTip=ink?_print.title:BloomText(@"定格在这一轮的 61.8034%",@"Freeze at 61.8034% of the cycle");
    _swellSlider.hidden=_amplitude.hidden=!wave;
    _inkButterfly.hidden=!ink;
    _chapter.hidden=mode!=Mode::Dragons;
    _description.frame=NSMakeRect(25,222,wave?166:ink?258:mode==Mode::Dragons?222:mode==Mode::BlackHole?532:420,20);
    // Fit the entire print inside the wide preview window.
    CGFloat previewWidth=wave?390:(isPainting(mode)?466:704);
    if(_surface.frame.size.width!=previewWidth){
        [CATransaction begin];[CATransaction setDisableActions:YES];
        _surface.frame=CGRectMake((704-previewWidth)*.5,0,previewWidth,262);
        _surface.drawableSize=CGSizeMake(2*previewWidth,524);
        [CATransaction commit];
    }
    for(NSInteger i=0;i<_scene.segmentCount;i++) if(catalog[i].mode==mode) _scene.selectedSegment=i;
    _speed.selectedSegment=speed; _light.selectedSegment=light;
    _intensity=light==0?.55f:(light==1?1.f:1.32f);
    _pause.title=paused?BloomText(@"继续",@"Play"):BloomText(@"暂停",@"Pause");
    _pause.image=[NSImage imageWithSystemSymbolName:paused?@"play.fill":@"pause.fill" accessibilityDescription:nil];
    _pause.imagePosition=NSImageLeft;
    NSString *host=native?BloomText(@"系统墙纸",@"System"):BloomText(@"桌面播放",@"Desktop");
    if(mode==Mode::Dragons)
        _description.stringValue=[NSString stringWithFormat:BloomText(@"九龙图  ·  陈容  ·  %@",@"Nine Dragons  ·  %@"),host];
    else if(mode==Mode::Crane)
        _description.stringValue=[NSString stringWithFormat:BloomText(@"纸鹤  ·  ASCII Bloom 原创  ·  %@",@"Paper Crane  ·  ASCII Bloom  ·  %@"),host];
    else if(mode==Mode::Kanagawa)
        _description.stringValue=native ?
          BloomText(@"神奈川冲浪里  ·  系统",@"Great Wave  ·  System") :
          BloomText(@"神奈川冲浪里  ·  桌面",@"Great Wave  ·  Desktop");
    else if(mode==Mode::Starry)
        _description.stringValue=native ?
          BloomText(@"星月夜  ·  梵高  ·  系统墙纸  ·  61.8% 原作帧",@"The Starry Night  ·  Van Gogh  ·  System wallpaper  ·  61.8%") :
          BloomText(@"星月夜  ·  梵高  ·  桌面播放  ·  61.8% 原作帧",@"The Starry Night  ·  Van Gogh  ·  Desktop  ·  61.8%");
    else if(mode==Mode::Sunrise)
        _description.stringValue=native ?
          BloomText(@"日出·印象  ·  莫奈  ·  系统墙纸  ·  61.8% 原作帧",@"Impression, Sunrise  ·  Monet  ·  System wallpaper  ·  61.8%") :
          BloomText(@"日出·印象  ·  莫奈  ·  桌面播放  ·  61.8% 原作帧",@"Impression, Sunrise  ·  Monet  ·  Desktop  ·  61.8%");
    else if(mode==Mode::Inkwell)
        _description.stringValue=[NSString stringWithFormat:BloomText(@"中秋帖  ·  %@  ·  %ld 列",@"Mid-Autumn  ·  %@  ·  %ld"),host,(long)_renderer.inkColumns];
    else if(mode==Mode::BlackHole)
        _description.stringValue=native ? BloomText(@"系统墙纸已启用。锁屏时会自动调整光带亮度。",@"System wallpaper enabled. The light shifts as your Mac locks.") :
            BloomText(@"黑洞  ·  桌面播放。可在系统墙纸和屏保中选用。",@"Orbit  ·  Desktop only. Also available in Wallpaper and Screen Saver.");
    else
        _description.stringValue=BloomText(@"此场景仅在桌面播放。锁屏沿用系统选中的墙纸。",@"Desktop only. Your Lock Screen keeps the wallpaper selected in System Settings.");
}
- (void)renderTime:(float)instant {
    if(!self.isVisible || !(self.occlusionState & NSWindowOcclusionStateVisible))return;
    id<CAMetalDrawable> d=[_surface nextDrawable];
    if(d)[_renderer renderTo:d.texture drawable:d time:instant mode:_mode brightness:_intensity];
}
@end
