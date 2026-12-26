#import "Controls.h"
#import <ServiceManagement/ServiceManagement.h>
#import <QuartzCore/QuartzCore.h>

static constexpr CGFloat panelWidth=704, stageHeight=248;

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
    NSSegmentedControl *_scene,*_aquariumScenes,*_speed,*_light,*_density;
    NSTextField *_densityTitle;
    NSTextField *_description,*_loginHint;
    NSButton *_pause,*_print,*_inkButterfly;
    NSView *_aquariumPanel;
    NSButton *_closeUp,*_display,*_tap,*_pointer;
    NSPopUpButton *_strain;
    NSSlider *_swellSlider;
    NSPopUpButton *_chapter;
    NSTextField *_amplitude;
    NSSwitch *_login;
    Mode _mode;
    float _intensity;
}
- (instancetype)init {
    if(!(self=[super initWithContentRect:NSMakeRect(0,0,panelWidth,618)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable
        backing:NSBackingStoreBuffered defer:NO])) return nil;
    self.title=@"ASCII Bloom"; self.releasedWhenClosed=NO; self.restorable=NO;
    self.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.backgroundColor=[NSColor colorWithSRGBRed:.105 green:.105 blue:.103 alpha:1];
    self.titlebarAppearsTransparent=YES;
    NSView *body=self.contentView;
    NSView *stage=[[NSView alloc] initWithFrame:NSMakeRect(0,370,panelWidth,stageHeight)];
    stage.wantsLayer=YES; [body addSubview:stage];
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    _surface=[CAMetalLayer layer]; _surface.device=device;
    _surface.pixelFormat=MTLPixelFormatBGRA8Unorm; _surface.opaque=YES;
    _surface.frame=stage.bounds; _surface.contentsScale=2;
    _surface.drawableSize=CGSizeMake(2*panelWidth,2*stageHeight);
    [stage.layer addSublayer:_surface];
    stage.accessibilityLabel=BloomText(@"墙纸实时预览",@"Live wallpaper preview");
    _renderer=[[Renderer alloc] initWithDevice:device shader:[NSBundle.mainBundle pathForResource:@"Ink" ofType:@"metal"]];
    if(!_renderer) return nil;

    NSString *artworks=BloomText(@"作品",@"Artworks");
    NSString *aquariums=BloomText(@"水族缸",@"Aquariums");
    textField(body,artworks,NSMakeRect(25,337,108,20),13);
    textField(body,aquariums,NSMakeRect(25,302,108,20),13);
    _scene=[self segments:@[BloomText(@"黑洞",@"Orbit"),BloomText(@"神奈川",@"Wave"),BloomText(@"星月夜",@"Starry"),BloomText(@"日出",@"Sunrise"),BloomText(@"中秋帖",@"Ink"),BloomText(@"九龙图",@"Dragons"),BloomText(@"纸鹤",@"Crane")]
                 rect:NSMakeRect(142,332,540,30) name:artworks];
    _aquariumScenes=[self segments:aquariumTitles() rect:NSMakeRect(142,297,540,30) name:aquariums];
    _scene.tag=_aquariumScenes.tag=NSInteger(Choice::Scene);
    divider(body,286);
    _print=actionButton(body,BloomText(@"原作定格",@"Print frame"),NSMakeRect(451,241,116,34),self,@selector(freeze:));
    _print.toolTip=BloomText(@"定格在这一轮的 61.8034%",@"Freeze at 61.8034% of the cycle");
    _pause=actionButton(body,@"",NSMakeRect(570,241,113,34),self,@selector(toggle:));
    _description=textField(body,@"",NSMakeRect(25,248,415,20),13,YES);
    _inkButterfly=[NSButton checkboxWithTitle:BloomText(@"显示墨蝶",@"Show butterfly") target:self action:@selector(toggleButterfly:)];
    _inkButterfly.frame=NSMakeRect(288,247,154,22);
    [body addSubview:_inkButterfly];
    _chapter=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(249,244,194,28) pullsDown:NO];
    [_chapter addItemsWithTitles:chapterTitles()];
    _chapter.target=self;_chapter.action=@selector(pickChapter:);
    _chapter.accessibilityLabel=BloomText(@"九龙图取景",@"Nine Dragons chapter");
    [body addSubview:_chapter];
    _amplitude=textField(body,@"",NSMakeRect(193,248,111,20),12);
    _swellSlider=[NSSlider sliderWithValue:defaultWavePercent minValue:0 maxValue:100 target:self action:@selector(adjust:)];
    _swellSlider.frame=NSMakeRect(303,246,134,22);
    _swellSlider.continuous=YES;
    _swellSlider.accessibilityLabel=BloomText(@"主浪摆幅",@"Wave amplitude");
    _swellSlider.toolTip=BloomText(@"0% 固定主浪，100% 恢复初版摆幅。水纹独立流动。",@"0% holds the crest still. 100% restores the full sweep. Currents keep flowing.");
    [body addSubview:_swellSlider];

    _aquariumPanel=[[NSView alloc] initWithFrame:NSMakeRect(22,205,662,34)];
    _aquariumPanel.hidden=YES;
    [body addSubview:_aquariumPanel];
    _closeUp=actionButton(_aquariumPanel,closeUpTitle(NO),NSMakeRect(0,0,174,34),self,@selector(pickAquariumAction:));
    _display=actionButton(_aquariumPanel,displayTitle(Mode::Amber),NSMakeRect(182,0,169,34),self,@selector(pickAquariumAction:));
    _tap=actionButton(_aquariumPanel,BloomText(@"轻敲缸壁",@"Tap glass"),NSMakeRect(359,0,121,34),self,@selector(pickAquariumAction:));
    _strain=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(0,3,174,28) pullsDown:NO];
    [_strain addItemsWithTitles:strainTitles()];
    _strain.target=self; _strain.action=@selector(pickStrain:);
    _strain.accessibilityLabel=BloomText(@"龙鱼品种",@"Arowana variety");
    [_aquariumPanel addSubview:_strain];
    _pointer=[NSButton checkboxWithTitle:BloomText(@"鼠标引鱼",@"Follow pointer") target:self action:@selector(pickAquariumAction:)];
    _pointer.frame=NSMakeRect(501,6,161,22);
    _pointer.toolTip=BloomText(@"在桌面上移动鼠标可引鱼。",@"Draw fish toward the pointer on the desktop.");
    [_aquariumPanel addSubview:_pointer];
    _closeUp.tag=aquariumTag(AquariumAction::CloseUp);
    _display.tag=aquariumTag(AquariumAction::Show);
    _tap.tag=aquariumTag(AquariumAction::Tap);
    _pointer.tag=aquariumTag(AquariumAction::Pointer);

    divider(body,201);
    NSString *densityTitle=BloomText(@"字符密度",@"Density");
    _densityTitle=textField(body,densityTitle,NSMakeRect(25,176,115,20),13);
    _density=[self segments:densityLabels(Mode::Starry) rect:NSMakeRect(142,171,540,30) name:densityTitle];
    _density.tag=NSInteger(Choice::Density);
    _density.toolTip=BloomText(@"单独保存这幅作品的字符密度。",@"Saved separately for each wallpaper.");
    divider(body,158);
    textField(body,BloomText(@"播放速度",@"Speed"),NSMakeRect(25,126,110,20),13);
    textField(body,BloomText(@"画面亮度",@"Brightness"),NSMakeRect(365,126,105,20),13);
    _speed=[self segments:@[@"0.5×",@"1×",@"1.5×"] rect:NSMakeRect(104,122,219,29) name:BloomText(@"播放速度",@"Speed")];
    _light=[self segments:@[BloomText(@"柔和",@"Soft"),BloomText(@"标准",@"Normal"),BloomText(@"明亮",@"Bright")]
                 rect:NSMakeRect(456,122,227,29) name:BloomText(@"画面亮度",@"Brightness")];
    _speed.tag=NSInteger(Choice::Speed);
    _light.tag=NSInteger(Choice::Light);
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
    if(control==_scene)index+=int(Mode::BlackHole);
    if(control==_aquariumScenes)index+=int(Mode::Amber);
    if(self.choose)self.choose(choiceTag(Choice(control.tag),index));
}
- (void)setInkFrame:(ink::Frame)frame { _renderer.inkFrame=frame; }
- (void)setHideInkButterfly:(BOOL)hidden {
    _renderer.hideInkButterfly=hidden;
    _inkButterfly.state=hidden?NSControlStateValueOff:NSControlStateValueOn;
}
- (void)setDensity:(NSInteger)value forMode:(Mode)mode {
    [_renderer setDensity:value forMode:mode];
    _densityTitle.stringValue=(mode==Mode::Inkwell||mode==Mode::BlackHole||isPaper(mode)||isAquarium(mode))?BloomText(@"密度（列）",@"Density (cols)") : BloomText(@"字符密度",@"Density");
    _density.accessibilityLabel=_densityTitle.stringValue;
    NSArray *labels=densityLabels(mode);
    for(int i=0;i<4;i++)[_density setLabel:labels[i] forSegment:i];
    _density.selectedSegment=value;
}
- (void)setDragonPanel:(NSInteger)value {
    _renderer.dragonPanel=value;
    [_chapter selectItemAtIndex:value-1];
}
- (void)pickChapter:(NSPopUpButton *)sender {
    if(self.choose && sender.indexOfSelectedItem>=0)self.choose(choiceTag(Choice::Chapter,1+sender.indexOfSelectedItem));
}
- (void)pickStrain:(NSPopUpButton *)sender {
    if(self.choose && sender.indexOfSelectedItem>=0)self.choose(choiceTag(Choice::Strain,sender.indexOfSelectedItem));
}
- (void)pickAquariumAction:(NSButton *)sender {
    if(self.choose)self.choose(sender.tag);
}
- (void)setAquarium:(AquaOptions)options cue:(AquaCue)cue mode:(Mode)mode paused:(BOOL)paused {
    _renderer.aquarium=options;
    _renderer.aquariumCue=cue;
    _aquariumPanel.hidden=!isAquarium(mode);
    BOOL closeView=AquaOptions::bit(mode)!=0;
    BOOL arowana=mode==Mode::Arowana;
    _closeUp.hidden=_display.hidden=!closeView;
    _strain.hidden=!arowana;
    NSRect tapFrame=_tap.frame;
    tapFrame.origin.x=closeView?359:arowana?182:0;
    _tap.frame=tapFrame;
    _closeUp.title=closeUpTitle(options.close(mode));
    _display.title=displayTitle(mode);
    [_strain selectItemAtIndex:options.strain];
    _pointer.state=options.pointer?NSControlStateValueOn:NSControlStateValueOff;
    _tap.enabled=!paused;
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
    _description.frame=NSMakeRect(25,248,wave?166:ink?258:mode==Mode::Dragons?222:(mode==Mode::BlackHole || isAquarium(mode))?532:420,20);
    // Fit the entire print inside the wide preview window.
    CGFloat previewWidth=wave?369:(isPainting(mode)||isAquarium(mode))?441:panelWidth;
    if(_surface.frame.size.width!=previewWidth){
        [CATransaction begin];[CATransaction setDisableActions:YES];
        _surface.frame=CGRectMake((panelWidth-previewWidth)*.5,0,previewWidth,stageHeight);
        _surface.drawableSize=CGSizeMake(2*previewWidth,2*stageHeight);
        [CATransaction commit];
    }
    NSSegmentedControl *active=isAquarium(mode)?_aquariumScenes:_scene;
    NSSegmentedControl *inactive=isAquarium(mode)?_scene:_aquariumScenes;
    inactive.selectedSegment=-1;
    active.selectedSegment=int(mode)-int(isAquarium(mode)?Mode::Amber:Mode::BlackHole);
    _speed.selectedSegment=speed; _light.selectedSegment=light;
    _intensity=light==0?.55f:(light==1?1.f:1.32f);
    _pause.title=paused?BloomText(@"继续",@"Play"):BloomText(@"暂停",@"Pause");
    _pause.image=[NSImage imageWithSystemSymbolName:paused?@"play.fill":@"pause.fill" accessibilityDescription:nil];
    _pause.imagePosition=NSImageLeft;
    NSString *host=native?BloomText(@"系统墙纸",@"System"):BloomText(@"桌面播放",@"Desktop");
    if(mode==Mode::Haoliang)
        _description.stringValue=[NSString stringWithFormat:BloomText(@"濠梁  ·  黑尾大勾  ·  %@",@"Haoliang  ·  Penguin Tetras  ·  %@"),host];
    else if(isAquarium(mode))
        _description.stringValue=[NSString stringWithFormat:@"%@  ·  %@",aquariumTitles()[int(mode)-int(Mode::Amber)],host];
    else if(mode==Mode::Dragons)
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
- (void)renderTime:(float)instant aquariumTime:(double)mediaTime {
    if(!self.isVisible || !(self.occlusionState & NSWindowOcclusionStateVisible))return;
    if(isAquarium(_mode))_renderer.aquariumTime=mediaTime;
    id<CAMetalDrawable> d=[_surface nextDrawable];
    if(d)[_renderer renderTo:d.texture drawable:d time:instant mode:_mode brightness:_intensity];
}
@end
