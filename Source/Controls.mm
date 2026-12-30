#import "Controls.h"
#import "PreviewGlass.h"
#import <ServiceManagement/ServiceManagement.h>
#import <QuartzCore/QuartzCore.h>
#include "Catalog.hpp"
#include "NightMoments.h"
#include <algorithm>

namespace {
NSColor *shelfColor(float r,float g,float b,float a=1) {
    return [NSColor colorWithSRGBRed:r green:g blue:b alpha:a];
}
NSColor *accent(){return shelfColor(.47,.86,.79);}
NSColor *mist(){return shelfColor(.66,.704,.714);}
NSImage *icon(NSString *symbol,CGFloat points=14) {
    NSImage *image=[NSImage imageWithSystemSymbolName:symbol accessibilityDescription:nil];
    return [image imageWithSymbolConfiguration:[NSImageSymbolConfiguration configurationWithPointSize:points weight:NSFontWeightMedium]];
}
NSTextField *labelOn(NSView *parent,NSString *text,CGFloat size,NSFontWeight weight,NSColor *color) {
    NSTextField *v=[NSTextField labelWithString:text];
    v.font=[NSFont systemFontOfSize:size weight:weight];
    v.textColor=color;
    v.lineBreakMode=NSLineBreakByTruncatingTail;
    [parent addSubview:v];return v;
}
NSButton *buttonOn(NSView *parent,NSString *name,id target,SEL action) {
    NSButton *v=[NSButton buttonWithTitle:name target:target action:action];
    v.bezelStyle=NSBezelStyleRounded;
    v.font=[NSFont systemFontOfSize:13];
    [parent addSubview:v];return v;
}
NSView *lineOn(NSView *parent) {
    NSView *v=[NSView new];v.wantsLayer=YES;
    v.layer.backgroundColor=shelfColor(1,1,1,.085).CGColor;
    [parent addSubview:v];return v;
}
NSString *captionForScene(Mode mode) {
    switch(mode){
        case Mode::BlackHole:return BloomText(@"灰阶 · 吸积盘",@"Grayscale · Accretion disk");
        case Mode::Kanagawa:return BloomText(@"葛饰北斋",@"Katsushika Hokusai");
        case Mode::Starry:return BloomText(@"文森特·梵高",@"Vincent van Gogh");
        case Mode::Sunrise:return BloomText(@"克劳德·莫奈",@"Claude Monet");
        case Mode::Inkwell:return BloomText(@"传王献之 · 行草",@"Attributed to Wang Xianzhi");
        case Mode::Dragons:return BloomText(@"陈容 · 水墨长卷",@"Chen Rong · Ink handscroll");
        case Mode::Crane:return BloomText(@"折纸 · 光影",@"Origami · Light and shadow");
        case Mode::Amber:return BloomText(@"沉木 · 灯鱼与米虾",@"Driftwood · Tetras and shrimp");
        case Mode::Creek:return BloomText(@"浅滩 · 逆流群游",@"River stones · Swimming upstream");
        case Mode::Garden:return BloomText(@"草缸 · 水下花园",@"Planted tank · Underwater garden");
        case Mode::Arowana:return BloomText(@"裸缸 · 独游",@"Bare tank · Solitary swimmer");
        case Mode::Haoliang:return BloomText(@"黑尾大勾 · 群游",@"Blackline tail tetras · Schooling");
        case Mode::Studio:return BloomText(@"自选组合",@"Custom stock");
        case Mode::Rain:return BloomText(@"雨巷 · 伞下的猫",@"A visitor in the rain");
        case Mode::Train:return BloomText(@"月夜河湾 · 靠窗座位",@"Moonlit river bend");
        case Mode::Whale:return BloomText(@"深海 · 蓝鲸过境",@"A blue whale in open water");
        case Mode::Snow:return BloomText(@"庭院 · 雪落竹梢",@"A courtyard under snow");
    }
    return @"";
}
}

// The left rail lists actual artworks. Each thumbnail is an offscreen
// render, using the same fixed character lattice as the live wallpaper.
@interface BloomShelf : NSView
@property(nonatomic,copy) void (^placeItems)(void);
@end
@implementation BloomShelf
- (BOOL)isFlipped {return YES;}
- (void)layout { [super layout];if(self.placeItems)self.placeItems(); }
@end

@interface BloomEntry : NSButton
@property(nonatomic,strong) NSImage *poster;
@property(nonatomic,assign) BOOL paused;
@property(nonatomic,assign) BOOL editor;
@end
@implementation BloomEntry {
    NSTrackingArea *_tracking;
    BOOL _over;
}
- (BOOL)isFlipped {return YES;}
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if(_tracking)[self removeTrackingArea:_tracking];
    _tracking=[[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingMouseEnteredAndExited|
        NSTrackingInVisibleRect|NSTrackingActiveInKeyWindow owner:self userInfo:nil];
    [self addTrackingArea:_tracking];
    _over=NO;
}
- (void)mouseEntered:(NSEvent *)event {_over=YES;self.needsDisplay=YES;}
- (void)mouseExited:(NSEvent *)event {_over=NO;self.needsDisplay=YES;}
- (void)drawRect:(NSRect)dirty {
    BOOL active=self.state==NSControlStateValueOn;
    const CGFloat w=NSWidth(self.bounds),h=NSHeight(self.bounds);
    if(active||_over||self.highlighted){
        [(active?shelfColor(.16,.279,.284):shelfColor(1,1,1,self.highlighted?.12:.06)) setFill];
        [[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(self.bounds,0,1) xRadius:8 yRadius:8] fill];
    }
    const CGFloat height=std::min(28.,h-10),width=round(height*16/9.);
    NSRect frame=NSMakeRect(8,round((h-height)*.5),width,height);
    NSBezierPath *outline=[NSBezierPath bezierPathWithRoundedRect:frame xRadius:4.5 yRadius:4.5];
    [NSGraphicsContext saveGraphicsState]; [outline addClip];
    [shelfColor(.08,.15,.17) setFill];[outline fill];
    if(self.poster)[self.poster drawInRect:frame fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1. respectFlipped:YES hints:nil];
    [NSGraphicsContext restoreGraphicsState];
    [shelfColor(1,1,1,.14) setStroke];outline.lineWidth=.65;[outline stroke];
    NSMutableParagraphStyle *style=[NSMutableParagraphStyle new];style.lineBreakMode=NSLineBreakByTruncatingTail;
    const CGFloat x=NSMaxX(frame)+10;
    [self.title drawInRect:NSMakeRect(x,round(h*.5)-9,w-x-24,19) withAttributes:@{
        NSFontAttributeName:[NSFont systemFontOfSize:13 weight:active?NSFontWeightSemibold:NSFontWeightMedium],
        NSForegroundColorAttributeName:active||self.editor?accent():shelfColor(.87,.894,.902),
        NSParagraphStyleAttributeName:style}];
    if(self.editor||active){
        CGFloat mid=round(h*.5);
        NSBezierPath *mark=[NSBezierPath bezierPath];
        mark.lineWidth=1.45;mark.lineCapStyle=NSLineCapStyleRound;
        if(self.editor){
            [mark moveToPoint:NSMakePoint(w-18,mid-4)];
            [mark lineToPoint:NSMakePoint(w-14,mid)];
            [mark lineToPoint:NSMakePoint(w-18,mid+4)];
        }else{
            for(int i=0;i<(self.paused?2:3);i++){
                double length=self.paused?3.5:i==1?5:i==2?3:2;
                double u=w-19+i*(self.paused?5:3.5);
                [mark moveToPoint:NSMakePoint(u,mid-length)];
                [mark lineToPoint:NSMakePoint(u,mid+length)];
            }
        }
        [accent() setStroke];[mark stroke];
    }
}
- (NSRect)focusRingMaskBounds{return self.bounds;}
- (void)drawFocusRingMask {[[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(self.bounds,0,1) xRadius:8 yRadius:8] fill];}
@end

@implementation BloomControls {
    BloomShelf *_home,*_rail,*_canvasBox,*_actions,*_playback;
    NSView *_separator,*_footerLine,*_settingsLine;
    NSScrollView *_collection;
    BloomShelf *_navigation;
    NSArray<BloomEntry *> *_entries;
    NSTextField *_artLabel,*_waterLabel,*_title,*_byline,*_densityTitle,*_speedLabel,*_lightLabel,*_emptyAction;
    NSSegmentedControl *_moments;
    NSButton *_pause,*_gear,*_system;
    NSPopover *_preferences;
    NSSwitch *_login;
    NSTextField *_loginHint;
    BloomPreviewGlass *_stage;
    Renderer *_renderer;
    Mode _mode;
    float _intensity;
    BOOL _paused;
    NSSegmentedControl *_speed,*_light,*_density;
    NSButton *_print,*_inkButterfly,*_closeUp,*_display,*_tap,*_editAquarium,*_pointer;
    NSPopUpButton *_strain,*_chapter;
    NSSlider *_swellSlider;
    NSTextField *_amplitude;
    AquaCue _localTap;
    double _displayedTime;
    aquarium::Plan _design;
    BOOL _closeView;
}
- (instancetype)init {
    NSRect room=NSScreen.mainScreen.visibleFrame;
    const CGFloat w=room.size.width>0?std::min(1040.,room.size.width-24):1040.;
    const CGFloat h=room.size.height>0?std::min(700.,room.size.height-56):700.;
    NSUInteger style=NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable;
    if(!(self=[super initWithContentRect:NSMakeRect(0,0,w,h) styleMask:style backing:NSBackingStoreBuffered defer:NO]))return nil;
    self.title=@"ASCII Bloom";
    self.releasedWhenClosed=NO;
    self.restorable=NO;
    self.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.backgroundColor=shelfColor(.062,.079,.087);
    self.titlebarAppearsTransparent=YES;
    self.acceptsMouseMovedEvents=YES;
    self.autorecalculatesKeyViewLoop=YES;
    self.contentMinSize=NSMakeSize(std::min(w,828.),std::min(h,552.));
    _mode=Mode::BlackHole;
    _design=aquarium::recommended(7);
    _home=[[BloomShelf alloc] initWithFrame:NSMakeRect(0,0,w,h)];
    _home.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    _home.wantsLayer=YES;_home.layer.backgroundColor=self.backgroundColor.CGColor;
    _home.appearance=self.appearance;
    self.contentView=_home;
    _rail=[BloomShelf new];
    _rail.wantsLayer=YES;
    _rail.layer.backgroundColor=shelfColor(.083,.104,.114).CGColor;
    [_home addSubview:_rail];
    _separator=lineOn(_home);
    [self buildShelf];
    [self buildInspector];
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    NSString *metal=[NSBundle.mainBundle pathForResource:@"Ink" ofType:@"metal"];
    _renderer=[[Renderer alloc] initWithDevice:device shader:metal];
    if(!_renderer)return nil;
    [self buildPreview:device];
    __weak BloomControls *owner=self;
    _home.placeItems=^{ [owner arrangeLibrary]; };
    [self arrangeLibrary];
    [self updateLogin];
    [self center];
    return self;
}
- (void)buildShelf {
    _collection=[NSScrollView new]; _collection.drawsBackground=NO;
    _collection.hasVerticalScroller=YES; _collection.autohidesScrollers=YES;
    _collection.scrollerStyle=NSScrollerStyleOverlay;
    _collection.accessibilityLabel=BloomText(@"墙纸收藏",@"Wallpaper library");
    [_rail addSubview:_collection];
    _navigation=[BloomShelf new];_collection.documentView=_navigation;
    _artLabel=labelOn(_navigation,BloomText(@"作品",@"Artworks"),12,NSFontWeightSemibold,mist());
    _waterLabel=labelOn(_navigation,BloomText(@"水族馆",@"Aquariums"),12,NSFontWeightSemibold,mist());
    NSMutableArray *buttons=[NSMutableArray new];
    for(auto mode:libraryOrder){
        const auto &spec=sceneSpec(mode);
        BloomEntry *row=[[BloomEntry alloc] initWithFrame:NSZeroRect];
        NSArray *shelfTitles=@[@"Orbit",@"Great Wave",@"Starry Night",@"Sunrise",@"Mid-Autumn",@"Nine Dragons",@"Paper Crane",
                               @"Amber",@"Stream",@"Green Valley",@"Arowana",@"Haoliang",@"My Aquarium",
                               @"Listening to Rain",@"Night Train",@"Blue Passage",@"Silent Snow"];
        row.title=BloomText(titleForScene(spec.mode),shelfTitles[int(spec.mode)-2]);
        row.target=self;row.action=@selector(openEntry:);
        row.bordered=NO;
        row.editor=spec.mode==Mode::Studio;
        NSString *art=[NSBundle.mainBundle pathForResource:@(spec.poster) ofType:@"png" inDirectory:@"Gallery"];
        if(art)row.poster=[[NSImage alloc] initWithContentsOfFile:art];
        row.accessibilityLabel=titleForScene(spec.mode);
        row.tag=choiceTag(Choice::Scene,int(spec.mode));
        row.toolTip=row.editor?BloomText(@"布置我的鱼缸，保留当前桌面",@"Edit your aquarium without changing the desktop"):titleForScene(spec.mode);
        [_navigation addSubview:row]; [buttons addObject:row];
    }
    _entries=buttons;
    _footerLine=lineOn(_rail);
    _gear=buttonOn(_rail,BloomText(@"通用设置",@"General settings"),self,@selector(preferences:));
    _gear.bordered=NO;_gear.imagePosition=NSImageLeft;_gear.alignment=NSTextAlignmentLeft;_gear.imageHugsTitle=YES;
    _gear.image=icon(@"gearshape",15);
    _gear.contentTintColor=mist();
    _gear.keyEquivalent=@","; _gear.keyEquivalentModifierMask=NSEventModifierFlagCommand;
    _gear.toolTip=BloomText(@"登录时启动与系统墙纸",@"Open at login and system wallpaper");
    [self makePreferences];
}
- (void)makePreferences {
    _preferences=[NSPopover new];_preferences.behavior=NSPopoverBehaviorTransient;
    NSViewController *controller=[NSViewController new];
    NSView *page=[[BloomShelf alloc] initWithFrame:NSMakeRect(0,0,324,173)];
    controller.view=page; _preferences.contentViewController=controller;
    NSTextField *title=labelOn(page,BloomText(@"登录时启动",@"Open at login"),14,NSFontWeightSemibold,NSColor.labelColor);
    title.frame=NSMakeRect(19,21,205,21);
    _login=[[NSSwitch alloc] initWithFrame:NSMakeRect(260,18,45,25)];
    _login.target=self;_login.action=@selector(setLogin:);_login.accessibilityLabel=title.stringValue;
    [page addSubview:_login];
    _loginHint=[NSTextField wrappingLabelWithString:@""];
    _loginHint.font=[NSFont systemFontOfSize:12];_loginHint.textColor=NSColor.secondaryLabelColor;
    _loginHint.frame=NSMakeRect(19,50,286,47);
    [page addSubview:_loginHint];
    lineOn(page).frame=NSMakeRect(19,103,286,1);
    NSButton *open=buttonOn(page,BloomText(@"打开系统墙纸设置",@"Open Wallpaper Settings"),self,@selector(openSettings:));
    open.frame=NSMakeRect(15,119,294,32);
    open.image=icon(@"arrow.up.forward",11);open.imagePosition=NSImageRight;
}
- (void)preferences:(id)sender {
    if(_preferences.shown){[_preferences performClose:nil];return;}
    [self updateLogin];
    [_preferences showRelativeToRect:_gear.bounds ofView:_gear preferredEdge:NSRectEdgeMaxX];
}
- (void)openEntry:(BloomEntry *)row {
    if(self.choose)self.choose(row.tag);
}
- (void)buildPreview:(id<MTLDevice>)device {
    _canvasBox=[BloomShelf new];
    _canvasBox.wantsLayer=YES;
    _canvasBox.layer.cornerRadius=14;
    _canvasBox.layer.masksToBounds=YES;
    _canvasBox.layer.backgroundColor=shelfColor(.025,.034,.04).CGColor;
    [_home addSubview:_canvasBox];
    _stage=[[BloomPreviewGlass alloc] initWithFrame:NSZeroRect];
    _stage.wantsLayer=YES;
    _stage.surface.device=device;
    _stage.surface.opaque=YES;
    _stage.surface.presentsWithTransaction=NO;
    _stage.surface.pixelFormat=MTLPixelFormatBGRA8Unorm;
    [_canvasBox addSubview:_stage];
    _stage.accessibilityElement=YES;
    _stage.accessibilityLabel=BloomText(@"实时预览",@"Live preview");
    __weak BloomControls *owner=self;
    _stage.resized=^{ [owner redrawPausedLibrary]; };
    _stage.pointed=^(CGPoint point,double speed){ [owner guideFish:point speed:speed]; };
    _stage.departed=^{ [owner stopGuiding]; };
    _stage.tapped=^(CGPoint point){ [owner previewTap:point]; };
}
- (void)redrawPausedLibrary {
    if(_paused && !self.isEditingTank && self.redrawStill && self.isVisible)self.redrawStill();
}
- (void)guideFish:(CGPoint)point speed:(double)speed {
    if(!_paused && _stage.interactive)[_renderer aquariumPointer:point speed:speed];
}
- (void)stopGuiding {
    [_stage forgetPointer]; [_renderer leaveAquarium];
}
- (void)previewTap:(CGPoint)point {
    if(!_paused && _stage.interactive){
        double now=self.playhead?self.playhead():_displayedTime;
        _localTap.trigger(_mode,false,now,point.x,point.y);
    }
}
- (void)resignKeyWindow {
    [self stopGuiding]; [super resignKeyWindow];
}


- (NSSegmentedControl *)segments:(NSArray *)titles choice:(Choice)choice title:(NSString *)title {
    NSSegmentedControl *control=[NSSegmentedControl segmentedControlWithLabels:titles
        trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(select:)];
    control.segmentDistribution=NSSegmentDistributionFillEqually;
    control.accessibilityLabel=title;
    control.tag=NSInteger(choice);
    [_playback addSubview:control];return control;
}
- (void)buildInspector {
    _title=labelOn(_home,@"",25,NSFontWeightSemibold,NSColor.labelColor);
    _byline=labelOn(_home,@"",12.5,NSFontWeightRegular,mist());
    _system=buttonOn(_home,@"",self,@selector(openSettings:));
    _system.image=icon(@"macwindow",14); _system.imagePosition=NSImageLeft; _system.imageHugsTitle=YES;
    _system.bordered=NO;
    _system.contentTintColor=mist();
    _system.toolTip=BloomText(@"打开系统墙纸设置",@"Open Wallpaper Settings");
    _pause=buttonOn(_home,@"",self,@selector(toggle:));
    _pause.imagePosition=NSImageLeft;
    _actions=[BloomShelf new];[_home addSubview:_actions];
    _moments=[NSSegmentedControl segmentedControlWithLabels:@[@"",@"",@""]
        trackingMode:NSSegmentSwitchTrackingMomentary target:self action:@selector(select:)];
    _moments.segmentDistribution=NSSegmentDistributionFillEqually;
    _moments.accessibilityLabel=BloomText(@"跳到片段",@"Jump to a moment");
    _moments.tag=NSInteger(Choice::Moment);
    [_actions addSubview:_moments];
    _print=buttonOn(_actions,@"",self,@selector(freeze:));
    _print.image=icon(@"viewfinder",13);_print.imagePosition=NSImageLeft;
    _print.toolTip=BloomText(@"定格在动画的原作帧",@"Pause at the original composition");
    _inkButterfly=[NSButton checkboxWithTitle:BloomText(@"显示墨蝶",@"Show butterfly") target:self action:@selector(toggleButterfly:)];
    [_actions addSubview:_inkButterfly];
    _chapter=[NSPopUpButton new];
    [_chapter addItemsWithTitles:chapterTitles()];
    _chapter.target=self;_chapter.action=@selector(pickChapter:);
    _chapter.accessibilityLabel=BloomText(@"九龙图取景",@"Nine Dragons chapter");
    [_actions addSubview:_chapter];
    _amplitude=labelOn(_actions,@"",12,NSFontWeightMedium,NSColor.labelColor);
    _swellSlider=[NSSlider sliderWithValue:defaultWavePercent minValue:0 maxValue:100 target:self action:@selector(adjust:)];
    _swellSlider.continuous=YES;
    _swellSlider.accessibilityLabel=BloomText(@"主浪摆幅",@"Wave amplitude");
    _swellSlider.toolTip=BloomText(@"0% 固定主浪，100% 恢复初版摆幅。水纹独立流动。",@"0% holds the crest still. 100% restores the full sweep. Currents keep flowing.");
    [_actions addSubview:_swellSlider];

    _closeUp=buttonOn(_actions,closeUpTitle(NO),self,@selector(pickAquariumAction:));
    _display=buttonOn(_actions,displayTitle(Mode::Amber),self,@selector(pickAquariumAction:));
    _tap=buttonOn(_actions,BloomText(@"轻敲缸壁",@"Tap glass"),self,@selector(pickAquariumAction:));
    _tap.image=icon(@"hand.tap",13);_tap.imagePosition=NSImageLeft;
    _editAquarium=buttonOn(_actions,editAquariumTitle(),self,@selector(pickAquariumAction:));
    _editAquarium.image=icon(@"slider.horizontal.3",13);_editAquarium.imagePosition=NSImageLeft;
    _strain=[NSPopUpButton new];[_strain addItemsWithTitles:strainTitles()];
    _strain.target=self; _strain.action=@selector(pickStrain:);
    _strain.accessibilityLabel=BloomText(@"龙鱼品种",@"Arowana variety");
    [_actions addSubview:_strain];
    _pointer=[NSButton checkboxWithTitle:BloomText(@"鼠标引鱼",@"Follow pointer") target:self action:@selector(pickAquariumAction:)];
    _pointer.toolTip=BloomText(@"桌面和预览中慢移指针引鱼，快速划过时鱼会避开。",@"Move slowly to attract fish. Swipe past to startle them.");
    [_actions addSubview:_pointer];
    _closeUp.tag=aquariumTag(AquariumAction::CloseUp);
    _display.tag=aquariumTag(AquariumAction::Show);
    _tap.tag=aquariumTag(AquariumAction::Tap);
    _pointer.tag=aquariumTag(AquariumAction::Pointer);
    _editAquarium.tag=aquariumTag(AquariumAction::Edit);
    _emptyAction=labelOn(_actions,@"",12,NSFontWeightRegular,mist());
    _settingsLine=lineOn(_home);
    _playback=[BloomShelf new];[_home addSubview:_playback];
    _densityTitle=labelOn(_playback,BloomText(@"字符密度",@"Density"),12,NSFontWeightMedium,mist());
    _speedLabel=labelOn(_playback,BloomText(@"播放速度",@"Speed"),12,NSFontWeightMedium,mist());
    _lightLabel=labelOn(_playback,BloomText(@"画面亮度",@"Brightness"),12,NSFontWeightMedium,mist());
    _density=[self segments:densityLabels(_mode) choice:Choice::Density title:_densityTitle.stringValue];
    _density.toolTip=BloomText(@"每幅墙纸单独保存字符密度。",@"Density is saved separately for each wallpaper.");
    _speed=[self segments:@[@"0.5×",@"1×",@"1.5×"] choice:Choice::Speed title:_speedLabel.stringValue];
    _light=[self segments:@[BloomText(@"柔和",@"Soft"),BloomText(@"标准",@"Normal"),BloomText(@"明亮",@"Bright")]
        choice:Choice::Light title:_lightLabel.stringValue];
}

- (void)arrangeLibrary {
    if(!_stage)return;
    const CGFloat width=NSWidth(_home.bounds),height=NSHeight(_home.bounds);
    const CGFloat rail=std::clamp(round(width*.208),194.,244.);
    const CGFloat inset=width<940?19:27;
    const CGFloat x=rail+inset, span=width-rail-2*inset;
    _rail.frame=NSMakeRect(0,0,rail,height);
    _separator.frame=NSMakeRect(rail,0,1,height);
    _gear.frame=NSMakeRect(21,height-44,rail-36,30);
    _footerLine.frame=NSMakeRect(14,height-55,rail-28,1);
    _collection.frame=NSMakeRect(0,0,rail,height-56);
    CGFloat row=std::clamp(floor((height-122)/_entries.count),34.,49.);
    CGFloat listWidth=NSWidth(_collection.contentView.bounds);
    CGFloat navHeight=std::max(height-56,_entries.count*row+66.);
    _navigation.frame=NSMakeRect(0,0,listWidth,navHeight);
    CGFloat gap=navHeight>height-56?17:10, y=8;
    _artLabel.frame=NSMakeRect(19,y,listWidth-40,17);
    y+=21;
    for(BloomEntry *entry in _entries){
        if(entry.tag==choiceTag(Choice::Scene,int(Mode::Amber))){
            y+=10;_waterLabel.frame=NSMakeRect(19,y,listWidth-40,17);y+=21;
        }
        entry.frame=NSMakeRect(9,y,listWidth-9-gap,row);
        y+=row;
    }
    const BOOL compact=height<628;
    const CGFloat header=compact?68:80;
    const CGFloat bottom=compact?85:102;
    const CGFloat actionH=compact?49:58;
    CGFloat previewH=std::min(round(span*9./16.),height-header-bottom-actionH);
    CGFloat boxWidth=std::min(span,round(previewH*16./9.));
    const CGFloat by=header+round(std::max(0.,height-header-previewH-bottom-actionH)*.4);
    const CGFloat bx=x+round((span-boxWidth)*.5);
    _title.frame=NSMakeRect(x,compact?6:12,span-237,35);
    _byline.frame=NSMakeRect(x+1,compact?41:49,span-194,19);
    _pause.frame=NSMakeRect(x+span-98,compact?15:21,102,34);
    _system.frame=NSMakeRect(x+span-248,compact?15:21,143,34);
    [CATransaction begin];[CATransaction setDisableActions:YES];
    _canvasBox.frame=NSMakeRect(bx,by,boxWidth,previewH);
    CGFloat w=_mode==Mode::Kanagawa?std::min(boxWidth,round(previewH*1.489)):boxWidth;
    _stage.frame=NSMakeRect(round((boxWidth-w)*.5),0,w,previewH);
    [_stage sizeSurface];
    [CATransaction commit];
    CGFloat bottomY=height-bottom;
    CGFloat actionY=by+previewH+round((bottomY-by-previewH-36)*.5);
    _actions.frame=NSMakeRect(x,actionY,span,36);
    _settingsLine.frame=NSMakeRect(x,bottomY,span,1);
    _playback.frame=NSMakeRect(x,bottomY+(compact?10:16),span,62);
    const CGFloat g=span<650?13:22;
    const CGFloat half=floor((span-2*g)*(_density.segmentCount>4?.269:.306));
    const CGFloat d=span-2*g-2*half;
    _densityTitle.frame=NSMakeRect(2,0,d-2,17);
    _speedLabel.frame=NSMakeRect(d+g+2,0,half-2,17);
    _lightLabel.frame=NSMakeRect(d+half+2*g+2,0,half-2,17);
    _density.frame=NSMakeRect(0,23,d,29);
    _speed.frame=NSMakeRect(d+g,23,half,29);
    _light.frame=NSMakeRect(d+half+2*g,23,half,29);
    [self placeActions];
}


- (void)placeActions {
    const CGFloat span=NSWidth(_actions.bounds);
    BOOL print=isPainting(_mode);
    BOOL tank=AquaOptions::interactive(_mode,_design.habitat);
    BOOL quick=AquaOptions::bit(_mode)!=0;
    _print.hidden=!print;
    _moments.hidden=!isNocturne(_mode);
    _moments.frame=NSMakeRect(0,3,std::min(span,390.),30);
    _inkButterfly.hidden=_mode!=Mode::Inkwell;
    _chapter.hidden=_mode!=Mode::Dragons;
    _swellSlider.hidden=_amplitude.hidden=_mode!=Mode::Kanagawa;
    _display.hidden=_closeUp.hidden=!quick;
    _strain.hidden=_mode!=Mode::Arowana;
    _editAquarium.hidden=_mode!=Mode::Studio;
    _tap.hidden=_pointer.hidden=!tank;
    _emptyAction.hidden=_mode!=Mode::BlackHole;
    _emptyAction.stringValue=BloomText(@"转速与播放速度同步，字符位置固定。",@"Disk speed follows playback. The character grid stays fixed.");
    _emptyAction.frame=NSMakeRect(0,9,span,20);
    _print.frame=NSMakeRect(-2,1,142,34);
    _inkButterfly.frame=NSMakeRect(span-154,7,154,22);
    _chapter.frame=NSMakeRect(span-225,3,225,30);
    _amplitude.frame=NSMakeRect(span-289,8,116,22);
    _swellSlider.frame=NSMakeRect(span-172,7,172,22);
    _tap.frame=NSMakeRect(-3,0,116,35);
    CGFloat tool=std::min(151.,floor((span-286)/2.));
    _closeUp.frame=NSMakeRect(120,0,tool,35);
    _display.frame=NSMakeRect(128+tool,0,tool,35);
    _strain.frame=NSMakeRect(0,3,168,30);
    _editAquarium.frame=NSMakeRect(tank?120:-3,0,159,35);
    CGFloat pointerW=[_pointer.title sizeWithAttributes:@{NSFontAttributeName:_pointer.font}].width+30;
    _pointer.frame=NSMakeRect(span-pointerW+1,7,pointerW,22);
}
- (BOOL)isEditingTank {return self.contentView!=_home;}
- (void)showEditor:(NSView *)page {
    if(!page||self.contentView==page)return;
    [_preferences performClose:nil];[self stopGuiding];
    [self makeFirstResponder:nil];
    page.frame=_home.bounds;
    self.contentView=page;
    self.title=BloomText(@"ASCII Bloom  ›  我的鱼缸",@"ASCII Bloom  ›  My Aquarium");
    [self recalculateKeyViewLoop];
}
- (void)showLibrary {
    if(!self.isEditingTank)return;
    [self makeFirstResponder:nil];
    _home.frame=self.contentView.bounds;
    self.contentView=_home;
    self.title=@"ASCII Bloom";
    [self arrangeLibrary];
    [self recalculateKeyViewLoop];
    [self makeFirstResponder:[_navigation viewWithTag:choiceTag(Choice::Scene,int(_mode))]];
}
- (BOOL)performKeyEquivalent:(NSEvent *)event {
    NSEventModifierFlags mask=event.modifierFlags&NSEventModifierFlagDeviceIndependentFlagsMask;
    if(self.isEditingTank && self.goBack && ((event.keyCode==53 && !(mask&NSEventModifierFlagCommand)) ||
        ((mask&NSEventModifierFlagCommand) && [event.charactersIgnoringModifiers isEqualToString:@"["]))){
        self.goBack();return YES;
    }
    return [super performKeyEquivalent:event];
}
- (void)cancelOperation:(id)sender {
    if(self.isEditingTank && self.goBack)self.goBack();
    else if(_preferences.shown)[_preferences performClose:nil];
    else [super cancelOperation:sender];
}
- (void)select:(NSSegmentedControl *)control {
    NSInteger index=control.selectedSegment;
    if(index<0 || index>=control.segmentCount)return;
    if(self.choose)self.choose(choiceTag(Choice(control.tag),index));
}
- (void)setInkFrame:(ink::Frame)frame { _renderer.inkFrame=frame; }
- (void)setHideInkButterfly:(BOOL)hidden {
    _renderer.hideInkButterfly=hidden;
    _inkButterfly.state=hidden?NSControlStateValueOff:NSControlStateValueOn;
}
- (void)setDensity:(NSInteger)value forMode:(Mode)mode {
    [_renderer setDensity:value forMode:mode];
    _densityTitle.stringValue=(mode==Mode::Inkwell||mode==Mode::BlackHole||isPaper(mode)||isAquarium(mode)||isNocturne(mode))?BloomText(@"密度（列）",@"Density (cols)") : BloomText(@"字符密度",@"Density");
    _density.accessibilityLabel=_densityTitle.stringValue;
    NSArray *labels=densityLabels(mode);
    if(_density.segmentCount!=NSInteger(labels.count)){
        _density.segmentCount=labels.count;
        _density.font=[NSFont systemFontOfSize:labels.count>4?11:13];
        _density.segmentDistribution=NSSegmentDistributionFillEqually;
        [self arrangeLibrary];
    }
    for(NSUInteger i=0;i<labels.count;i++)[_density setLabel:labels[i] forSegment:i];
    _density.selectedSegment=std::clamp<NSInteger>(value,0,labels.count-1);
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
    _stage.interactive=AquaOptions::interactive(mode,_design.habitat)&&!paused&&!options.close(mode);
    _stage.accessibilityRole=_stage.interactive?NSAccessibilityButtonRole:NSAccessibilityImageRole;
    _stage.accessibilityLabel=_stage.interactive?BloomText(@"实时鱼缸预览，轻敲缸壁",@"Live aquarium preview, tap the glass"):
                                               BloomText(@"实时预览",@"Live preview");
    if(!_stage.interactive || !options.pointer || _mode!=mode)[self stopGuiding];
    _closeView=options.close(mode);
    _closeUp.title=closeUpTitle(_closeView);
    _display.title=displayTitle(mode);
    [_strain selectItemAtIndex:options.strain];
    _pointer.state=options.pointer?NSControlStateValueOn:NSControlStateValueOff;
    _tap.enabled=!paused;
}
- (void)setStudioPlan:(aquarium::Plan)plan {
    _design=plan;
    _renderer.studioPlan=plan;
    BloomEntry *editor=(BloomEntry *)[_navigation viewWithTag:choiceTag(Choice::Scene,int(Mode::Studio))];
    int id=plan.habitat;
    if(!aquarium::valid(plan))return;
    NSString *key=[NSString stringWithFormat:@"tank-%d",id];
    NSString *path=[NSBundle.mainBundle pathForResource:key ofType:@"png" inDirectory:@"Studio"];
    if(path && ![editor.identifier isEqual:key]){
        editor.identifier=key;
        editor.poster=[[NSImage alloc] initWithContentsOfFile:path];
        editor.needsDisplay=YES;
    }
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
- (void)openSettings:(id)sender { [_preferences performClose:nil]; if(self.settings)self.settings(); }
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
    if(_mode!=mode){_localTap={};[self stopGuiding];}
    _mode=mode;_paused=paused;
    _title.stringValue=titleForScene(mode);
    if(isNocturne(mode))for(int i=0;i<3;i++){
        const auto &cue=nightMoments[nightIndex(mode)][i];
        [_moments setLabel:BloomText(@(cue.zh),@(cue.en)) forSegment:i];
    }
    if(mode==Mode::Studio){
        const auto& home=aquarium::habitat(_design.habitat);
        NSString *name=BloomText(@(home.zh),@(home.en));
        int solo=aquarium::bettaIn(_design);
        if(solo>=0){
            const auto& fish=aquarium::species(solo);
            _byline.stringValue=[NSString stringWithFormat:@"%@  ·  %@",name,BloomText(@(fish.zh),@(fish.en))];
        }else _byline.stringValue=[NSString stringWithFormat:BloomText(@"%@  ·  %d 只居民",@"%@  ·  %d residents"),name,_design.total()];
    }else _byline.stringValue=captionForScene(mode);
    _system.title=native?BloomText(@" 系统墙纸 ↗",@" System wallpaper ↗"):BloomText(@" 桌面播放 ↗",@" Desktop only ↗");
    _system.image=icon(native?@"display":@"macwindow",13);
    _system.toolTip=native?BloomText(@"当前桌面正在使用系统墙纸。打开系统设置",@"Playing as the system wallpaper. Open Settings"):
                           BloomText(@"应用正在播放桌面，锁屏沿用系统设置。打开墙纸设置",@"The app draws the desktop. Open Settings for the Lock Screen.");
    _print.title=mode==Mode::Inkwell?BloomText(@"全卷定格",@"Full scroll"):mode==Mode::Crane?BloomText(@"折光定格",@"Still light"):
                                      BloomText(@"原作定格",@"Print frame");
    _speed.selectedSegment=speed; _light.selectedSegment=light;
    _intensity=light==0?.55f:(light==1?1.f:1.32f);
    _pause.title=paused?BloomText(@"继续",@"Play"):BloomText(@"暂停",@"Pause");
    _pause.image=icon(paused?@"play.fill":@"pause.fill",12);
    for(BloomEntry *entry in _entries){
        BOOL chosen=entry.tag==choiceTag(Choice::Scene,int(mode));
        entry.state=chosen?NSControlStateValueOn:NSControlStateValueOff;
        entry.paused=paused;
        entry.accessibilityValue=chosen?BloomText(@"当前墙纸",@"Current wallpaper"):@"";
        entry.needsDisplay=YES;
        if(chosen)[_navigation scrollRectToVisible:entry.frame];
    }
    [self arrangeLibrary];
}
- (void)renderTime:(float)instant aquariumTime:(double)mediaTime {
    if(self.isEditingTank || !self.isVisible || !(self.occlusionState&NSWindowOcclusionStateVisible))return;
    _displayedTime=mediaTime;
    if(isAquarium(_mode)){
        _renderer.aquariumTime=mediaTime;
        if(_renderer.aquarium.pointer)[_stage samplePointerAt:CACurrentMediaTime()];
        AquaCue cue=_renderer.aquariumCue;
        if(_localTap.scene==int(_mode) && _localTap.knock>cue.knock && _localTap.knock<=mediaTime){
            cue.trigger(_mode,false,_localTap.knock,_localTap.x,_localTap.y);
            _renderer.aquariumCue=cue;
        }
    }
    id<CAMetalDrawable> d=[_stage.surface nextDrawable];
    if(d)[_renderer renderTo:d.texture drawable:d time:instant mode:_mode brightness:_intensity];
}
@end
