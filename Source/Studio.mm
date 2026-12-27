#import "Studio.h"
#import "PreviewGlass.h"
#include "Aquarium/GlassInput.hpp"
#import <QuartzCore/QuartzCore.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

using aquarium::Plan;

static bool studioChinese() {
    static const bool chinese=[NSLocale.preferredLanguages.firstObject hasPrefix:@"zh"];
    return chinese;
}
static NSString *studioText(NSString *zh,NSString *en) {
    return studioChinese()?zh:en;
}
static NSString *localized(const char *zh,const char *en) {
    return @(studioChinese()?zh:en);
}
static constexpr int habitatBandCount=5, bettaPortraitColumns=2, bettaDefaultLevel=3;
static NSColor *inkColor(CGFloat red,CGFloat green,CGFloat blue,CGFloat alpha=1) {
    return [NSColor colorWithSRGBRed:red green:green blue:blue alpha:alpha];
}
static NSColor *lagoonAccent() { return inkColor(.47,.86,.79); }
static CGFloat tileCaptionHeight() { return studioChinese()?24.:32.; }

static NSTextField *label(NSString *title,CGFloat size,NSFontWeight weight,NSColor *color) {
    NSTextField *result=[NSTextField labelWithString:title];
    result.font=[NSFont systemFontOfSize:size weight:weight];
    result.textColor=color;
    result.lineBreakMode=NSLineBreakByTruncatingTail;
    return result;
}
static NSButton *button(NSString *title,id target,SEL action) {
    NSButton *result=[NSButton buttonWithTitle:title target:target action:action];
    result.bezelStyle=NSBezelStyleRounded;
    return result;
}
static NSImage *studioImage(NSString *kind,int index) {
    NSString *name=[NSString stringWithFormat:@"%@-%d",kind,index];
    NSString *path=[NSBundle.mainBundle pathForResource:name ofType:@"png" inDirectory:@"Studio"];
    return path?[[NSImage alloc] initWithContentsOfFile:path]:nil;
}
static NSSegmentedControl *studioPicker(NSArray<NSString *> *titles,NSString *name,id target,SEL action) {
    NSSegmentedControl *picker=[NSSegmentedControl segmentedControlWithLabels:titles
        trackingMode:NSSegmentSwitchTrackingSelectOne target:target action:action];
    picker.accessibilityLabel=name;
    picker.segmentDistribution=NSSegmentDistributionFillEqually;
    return picker;
}
static void glass(NSView *view,CGFloat radius,NSColor *fill) {
    view.wantsLayer=YES;
    view.layer.cornerRadius=radius;
    view.layer.backgroundColor=fill.CGColor;
    view.layer.borderColor=inkColor(1,1,1,.09).CGColor;
    view.layer.borderWidth=1.;
}

@interface StudioView : NSView @end
@implementation StudioView
- (BOOL)isFlipped { return YES; }
@end

// A native button keeps focus, keyboard activation and accessibility while
// its image and caption fill the tile at different window sizes.
// A radio cell normally tracks only its text and indicator. Our poster
// replaces both, so the tracking rect must match the whole visible card.
@interface StudioPosterCell : NSButtonCell @end
@implementation StudioPosterCell
- (NSCellHitResult)hitTestForEvent:(NSEvent *)event inRect:(NSRect)rect ofView:(NSView *)view {
    NSPoint point=[view convertPoint:event.locationInWindow fromView:nil];
    if(!self.enabled || !NSMouseInRect(point,rect,view.isFlipped))return NSCellHitNone;
    return NSCellHitContentArea|NSCellHitTrackableArea;
}
@end

@interface StudioTile : NSButton
@property(nonatomic,strong) NSImage *art;
@property(nonatomic) BOOL fitArt;
@property(nonatomic) int navigationColumns;
@property(nonatomic,copy) void (^navigate)(int offset);
@end
@implementation StudioTile
+ (Class)cellClass { return StudioPosterCell.class; }
- (BOOL)isFlipped { return YES; }
- (void)drawRect:(NSRect)dirty {
    bool selected=self.state==NSControlStateValueOn;
    NSRect frame=NSInsetRect(self.bounds,.5,.5);
    NSBezierPath *tile=[NSBezierPath bezierPathWithRoundedRect:frame xRadius:9 yRadius:9];
    [inkColor(.088,.113,.127) setFill]; [tile fill];
    CGFloat caption=tileCaptionHeight();
    NSRect image=NSMakeRect(2,2,NSWidth(frame)-3,NSHeight(frame)-caption-1);
    [NSGraphicsContext saveGraphicsState];
    [tile addClip];
    if(self.art && !NSIsEmptyRect(image)){
        NSSize source=self.art.size;
        if(source.width>0 && source.height>0){
            CGFloat scale=self.fitArt?std::min(image.size.width/source.width,image.size.height/source.height):
                std::max(image.size.width/source.width,image.size.height/source.height);
            NSRect art=NSMakeRect(NSMidX(image)-source.width*scale*.5,NSMidY(image)-source.height*scale*.5,
                                 source.width*scale,source.height*scale);
            NSRectClip(image);
            [self.art drawInRect:art fromRect:NSZeroRect operation:NSCompositingOperationSourceOver
                       fraction:1 respectFlipped:YES hints:nil];
        }
    }
    [NSGraphicsContext restoreGraphicsState];
    if(self.highlighted){[inkColor(.57,.94,.86,.13) setFill];[tile fill];}
    NSColor *edge=selected||self.highlighted?lagoonAccent():inkColor(1,1,1,.12);
    [edge setStroke]; tile.lineWidth=selected?1.6:1; [tile stroke];

    NSMutableParagraphStyle *paragraph=[NSMutableParagraphStyle new];
    paragraph.alignment=NSTextAlignmentCenter;
    paragraph.lineBreakMode=NSLineBreakByWordWrapping;
    NSDictionary *style=@{NSFontAttributeName:[NSFont systemFontOfSize:11 weight:selected?NSFontWeightSemibold:NSFontWeightMedium],
                          NSForegroundColorAttributeName:selected?lagoonAccent():NSColor.labelColor,
                          NSParagraphStyleAttributeName:paragraph};
    CGFloat textWidth=NSWidth(frame)-7;
    NSStringDrawingOptions draw=NSStringDrawingUsesLineFragmentOrigin|NSStringDrawingTruncatesLastVisibleLine;
    CGFloat textHeight=ceil(NSHeight([self.title boundingRectWithSize:NSMakeSize(textWidth,caption)
                                                             options:draw attributes:style]));
    [self.title drawWithRect:NSMakeRect(4,NSHeight(frame)-(caption+textHeight)*.5,textWidth,textHeight)
                    options:draw attributes:style];
}
- (NSRect)focusRingMaskBounds { return self.bounds; }
- (void)drawFocusRingMask {
    [[NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:9 yRadius:9] fill];
}
- (void)keyDown:(NSEvent *)event {
    NSString *keys=event.charactersIgnoringModifiers;
    if(self.navigate && keys.length==1){
        switch([keys characterAtIndex:0]){
            case NSLeftArrowFunctionKey:self.navigate(-1);return;
            case NSRightArrowFunctionKey:self.navigate(1);return;
            case NSUpArrowFunctionKey:if(self.navigationColumns){self.navigate(-self.navigationColumns);return;}break;
            case NSDownArrowFunctionKey:if(self.navigationColumns){self.navigate(self.navigationColumns);return;}break;
        }
    }
    [super keyDown:event];
}
@end

@implementation BloomPreviewGlass {
    NSTrackingArea *_tracking;
    aquarium::GlassInput _motion;
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (CALayer *)makeBackingLayer { return [CAMetalLayer layer]; }
- (CAMetalLayer *)surface { return (CAMetalLayer *)self.layer; }
- (void)sizeSurface {
    CGFloat scale=self.window?self.window.backingScaleFactor:2.;
    const CGFloat width=NSWidth(self.bounds), height=NSHeight(self.bounds);
    if(width<1 || height<1)return;
    scale=std::min(scale,1600./width);
    CAMetalLayer *surface=self.surface;
    const CGSize target=CGSizeMake(lround(width*scale),lround(height*scale));
    if(CGSizeEqualToSize(surface.drawableSize,target)&&surface.contentsScale==scale)return;
    surface.contentsScale=scale;
    surface.drawableSize=target;
    if(self.resized)self.resized();
}
- (void)viewDidChangeBackingProperties {
    [super viewDidChangeBackingProperties];
    [self sizeSurface];
}
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if(_tracking)[self removeTrackingArea:_tracking];
    _tracking=[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingInVisibleRect|NSTrackingActiveInKeyWindow|NSTrackingMouseEnteredAndExited|NSTrackingMouseMoved
        owner:self userInfo:nil];
    [self addTrackingArea:_tracking];
}
- (void)mouseMoved:(NSEvent *)event {
    if(!self.interactive)return;
    const NSRect rect=self.bounds;
    NSPoint p=[self convertPoint:event.locationInWindow fromView:nil];
    if(NSIsEmptyRect(rect)||!NSPointInRect(p,rect))return;
    _motion.observe((p.x-NSMinX(rect))/NSWidth(rect),(p.y-NSMinY(rect))/NSHeight(rect));
}
- (void)samplePointerAt:(double)now {
    if(!self.interactive||NSIsEmptyRect(self.bounds))return;
    if(_motion.sample(now,NSWidth(self.bounds)/NSHeight(self.bounds)) && self.pointed)
        self.pointed(CGPointMake(_motion.u,_motion.v),_motion.speed);
}
- (void)mouseEntered:(NSEvent *)event { [self mouseMoved:event]; }
- (void)mouseDragged:(NSEvent *)event { [self mouseMoved:event]; }
- (void)mouseExited:(NSEvent *)event {
    [self forgetPointer];
    if(self.interactive && self.departed)self.departed();
}
- (void)forgetPointer { _motion.clear(); }
- (void)mouseDown:(NSEvent *)event {
    if(!self.interactive)return;
    [self mouseMoved:event];
    if(self.tapped && _motion.inside)self.tapped(CGPointMake(_motion.u,_motion.v));
}
- (BOOL)accessibilityPerformPress {
    if(!self.interactive || !self.tapped)return NO;
    self.tapped(CGPointMake(.50,.44));
    return YES;
}
- (void)keyDown:(NSEvent *)event {
    if([event.charactersIgnoringModifiers isEqualToString:@" "] && [self accessibilityPerformPress])return;
    [super keyDown:event];
}
@end

@interface StudioFishRow : NSView
@property(nonatomic,readonly) int speciesID;
- (instancetype)initWithSpecies:(int)index target:(id)target add:(SEL)add remove:(SEL)remove;
- (void)updateFromPlan:(const Plan &)plan;
@end
@implementation StudioFishRow {
    NSImageView *_image;
    NSTextField *_name,*_behavior,*_count;
    NSString *_fullBehavior;
    NSButton *_minus,*_plus;
    StudioView *_rule;
}
- (instancetype)initWithSpecies:(int)index target:(id)target add:(SEL)add remove:(SEL)remove {
    if(!(self=[super initWithFrame:NSZeroRect]))return nil;
    _speciesID=index;
    const auto &fish=aquarium::species(index);
    NSString *name=localized(fish.zh,fish.en);
    _image=[[NSImageView alloc] initWithFrame:NSZeroRect];
    _image.image=studioImage(@"fish",index);
    if(!_image.image)_image.image=[NSImage imageWithSystemSymbolName:@"fish" accessibilityDescription:nil];
    _image.imageScaling=NSImageScaleProportionallyUpOrDown;
    _image.contentTintColor=NSColor.secondaryLabelColor;
    _name=[NSTextField wrappingLabelWithString:name];
    _name.font=[NSFont systemFontOfSize:13 weight:NSFontWeightMedium];
    _name.maximumNumberOfLines=2;
    _behavior=label(localized(fish.moveZh,fish.moveEn),11,NSFontWeightRegular,NSColor.secondaryLabelColor);
    _count=label(@"0",12,NSFontWeightSemibold,NSColor.labelColor);
    _count.font=[NSFont monospacedDigitSystemFontOfSize:12 weight:NSFontWeightSemibold];
    _count.alignment=NSTextAlignmentCenter;
    _count.lineBreakMode=NSLineBreakByClipping;
    _minus=button(@"−",target,remove); _plus=button(@"+",target,add);
    _minus.tag=_plus.tag=index;
    NSImageSymbolConfiguration *size=[NSImageSymbolConfiguration configurationWithPointSize:16 weight:NSFontWeightMedium];
    _minus.image=[[NSImage imageWithSystemSymbolName:@"minus.circle" accessibilityDescription:nil] imageWithSymbolConfiguration:size];
    _plus.image=[[NSImage imageWithSystemSymbolName:@"plus.circle.fill" accessibilityDescription:nil] imageWithSymbolConfiguration:size];
    _minus.imagePosition=_plus.imagePosition=NSImageOnly;
    _minus.bordered=_plus.bordered=NO;
    _minus.contentTintColor=NSColor.secondaryLabelColor;
    _plus.contentTintColor=lagoonAccent();
    _minus.accessibilityLabel=[NSString stringWithFormat:studioText(@"移出一只%@",@"Remove one %@"),name];
    _plus.accessibilityLabel=[NSString stringWithFormat:studioText(@"放入%@",@"Add %@"),name];
    _rule=[StudioView new];
    _rule.wantsLayer=YES; _rule.layer.backgroundColor=inkColor(1,1,1,.065).CGColor;
    for(NSView *view in @[_image,_name,_behavior,_minus,_count,_plus,_rule])[self addSubview:view];
    return self;
}
- (BOOL)isFlipped { return YES; }
- (void)layout {
    [super layout];
    CGFloat width=NSWidth(self.bounds), height=NSHeight(self.bounds);
    CGFloat inset=width<239?46:55;
    _image.frame=NSMakeRect(5,10,inset-12,height-20);
    CGFloat textWidth=width-inset-81;
    BOOL wrapped=[_name.stringValue sizeWithAttributes:@{NSFontAttributeName:_name.font}].width>textWidth-4;
    _name.frame=NSMakeRect(inset,wrapped?4:8,textWidth,wrapped?32:19);
    _behavior.frame=NSMakeRect(inset,wrapped?35:28,textWidth,16);
    if(_fullBehavior){
        NSString *fit=_fullBehavior;
        NSRange gap=[fit rangeOfString:@" · "];
        if(gap.location!=NSNotFound && _speciesID!=14 &&
           [fit sizeWithAttributes:@{NSFontAttributeName:_behavior.font}].width>textWidth-4)
            fit=[fit substringFromIndex:NSMaxRange(gap)];
        if(![_behavior.stringValue isEqual:fit])_behavior.stringValue=fit;
    }
    _minus.frame=NSMakeRect(width-79,12,27,29);
    _count.frame=NSMakeRect(width-52,17,25,19);
    _plus.frame=NSMakeRect(width-27,12,27,29);
    _rule.frame=NSMakeRect(inset,height-1,width-inset,1);
}
- (void)updateFromPlan:(const Plan &)plan {
    const auto &fish=aquarium::species(_speciesID);
    int count=plan.count[_speciesID];
    const char *why=aquarium::reason(plan,_speciesID,studioChinese());
    _count.stringValue=[NSString stringWithFormat:@"%d",count];
    _count.accessibilityLabel=[NSString stringWithFormat:studioText(@"%@ · %d 只",@"%@ · %d in the tank"),_name.stringValue,count];
    _minus.enabled=count>0;
    _plus.enabled=why==nullptr;
    NSString *move=localized(fish.moveZh,fish.moveEn);
    NSString *detail=why?@(why):move;
    NSRange separator=[move rangeOfString:@" · "];
    NSString *actionTag=studioChinese() || separator.location==NSNotFound?move:[move substringFromIndex:NSMaxRange(separator)];
    const auto access=aquarium::eligibility(plan,_speciesID);
    const bool explain=access==aquarium::Admission::Conflict;
    if(_speciesID==14)actionTag=studioText(@"混养 · 小体型",@"Community betta");
    _fullBehavior=explain?detail:actionTag;
    _behavior.stringValue=_fullBehavior;
    self.needsLayout=YES;
    _behavior.textColor=explain?inkColor(.83,.74,.59):NSColor.secondaryLabelColor;
    _name.toolTip=[NSString stringWithFormat:@"%@\n%@ · %@",_name.stringValue,@(fish.latin),move];
    if(_plus.enabled){
        int amount=count?1:std::max(1,aquarium::suggestedAdd(plan,_speciesID));
        _plus.toolTip=[NSString stringWithFormat:studioText(@"放入 %d 只",@"Add %d"),amount];
    } else {_plus.toolTip=detail;}
    _behavior.toolTip=why?[NSString stringWithFormat:@"%@\n%@",move,detail]:detail;
}
@end

static NSString *draftKey(int habitat) {
    return [NSString stringWithFormat:@"studioDraft%d",habitat];
}
static NSString *columnKey(int habitat) {
    return [NSString stringWithFormat:@"studioDensity%d",habitat];
}
static NSString *residentModeKey(int scape) {
    return [NSString stringWithFormat:@"studioResidentMode%d",scape];
}
struct DraftStep {Plan plan;NSInteger level;};
@implementation BloomStudio {
    StudioView *_sidebar,*_list;
    BloomPreviewGlass *_tank;
    Renderer *_renderer;
    NSTextField *_title,*_details,*_status,*_unavailable,*_hint,*_chooseTitle,*_stockTitle,*_stockTotal,*_stockNote;
    NSButton *_apply,*_undo,*_suggest,*_backButton,*_resume,*_removeBetta;
    NSTextField *_densityLabel,*_framingLabel,*_illuminationLabel;
    NSSegmentedControl *_densityControl,*_framingControl,*_illuminationControl;
    BOOL _activePage,_previewOnly,_pendingStill;
    NSPopUpButton *_actions;
    NSMenuItem *_clear,*_restore;
    NSSegmentedControl *_habitatBand,*_residentMode;
    NSScrollView *_scroll;
    NSArray<StudioTile *> *_tiles,*_bettaTiles;
    NSArray<StudioFishRow *> *_rows;

    std::array<Plan,aquarium::habitatCount> _drafts;
    std::array<std::vector<DraftStep>,aquarium::habitatCount> _history;
    std::array<NSInteger,aquarium::habitatCount> _levels;
    int _habitat;
    std::array<int,habitatBandCount> _recentScape;
    std::array<int,aquarium::habitatCount> _layoutForScape;
    Plan _applied,_onEntry;
    BOOL _hasApplied,_hasLastApplied;
    AquaCue _cue;
    double _mediaTime,_lastFrame,_speed;
    NSInteger _density,_appliedDensity;
    float _light;
    NSTimer *_timer;
    int _failedFrames;
}

- (BOOL)isFlipped {return YES;}
- (instancetype)initWithPlan:(Plan)initial {
    if(!(self=[super initWithFrame:NSMakeRect(0,0,1040,700)]))return nil;
    self.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    self.wantsLayer=YES;
    self.layer.backgroundColor=inkColor(.062,.079,.087).CGColor;
    self.accessibilityLabel=studioText(@"我的鱼缸",@"My Aquarium");
    _density=_appliedDensity=1;_levels.fill(-1); _speed=1.; _light=1.;
    [self loadDrafts:initial];

    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    NSString *shader=[NSBundle.mainBundle pathForResource:@"Ink" ofType:@"metal"];
    _renderer=[[Renderer alloc] initWithDevice:device shader:shader];
    if(!_renderer)return nil;
    AquaOptions previewOptions{};
    previewOptions.pointer=true;
    _renderer.aquarium=previewOptions;

    _backButton=button(studioText(@"返回",@"Back"),self,@selector(returnToLibrary:));
    _backButton.image=[NSImage imageWithSystemSymbolName:@"chevron.backward" accessibilityDescription:nil];
    _backButton.imagePosition=NSImageLeft;
    _backButton.accessibilityLabel=studioText(@"返回控制台",@"Back to library");
    _backButton.toolTip=studioText(@"返回控制台  Esc / ⌘[",@"Back to library  Esc / ⌘[");
    _densityLabel=label(studioText(@"字符密度",@"Columns"),12,NSFontWeightMedium,NSColor.secondaryLabelColor);
    _densityControl=studioPicker(@[],studioText(@"我的鱼缸密度（列）",@"My Aquarium density in columns"),
                                 self,@selector(selectDensity:));
    _densityControl.toolTip=studioText(@"当前鱼缸单独保存。点「用作桌面」后生效。",@"Saved for this tank. Choose Use as Desktop to apply it.");
    _framingLabel=label(studioText(@"构图",@"Framing"),12,NSFontWeightMedium,NSColor.secondaryLabelColor);
    _framingControl=studioPicker(@[studioText(@"原比例",@"Original"),studioText(@"标准",@"Standard"),studioText(@"近景",@"Close-up")],
                                _framingLabel.stringValue,self,@selector(selectFraming:));
    _framingControl.toolTip=studioText(@"斗鱼约占画面宽度的 9.5%、20% 或 24.5%",@"The betta spans about 9.5%, 20%, or 24.5% of the scene width");
    _illuminationLabel=label(studioText(@"灯光",@"Lighting"),12,NSFontWeightMedium,NSColor.secondaryLabelColor);
    _illuminationControl=studioPicker(@[studioText(@"柔光",@"Soft"),studioText(@"射灯",@"Spotlight"),studioText(@"晴天",@"Daylight")],
                                     _illuminationLabel.stringValue,self,@selector(selectIllumination:));
    for(NSControl *control in @[_densityControl,_framingControl,_illuminationControl])control.controlSize=NSControlSizeSmall;
    _resume=button(studioText(@"播放预览",@"Play preview"),self,@selector(resumePlayback:));
    _resume.image=[NSImage imageWithSystemSymbolName:@"play.fill" accessibilityDescription:nil];
    _resume.imagePosition=NSImageLeft;
    _resume.hidden=YES;
    _title=label(@"",27,NSFontWeightSemibold,NSColor.labelColor);
    _details=label(@"",12,NSFontWeightMedium,NSColor.secondaryLabelColor);
    _status=label(@"",12,NSFontWeightMedium,NSColor.secondaryLabelColor);
    _status.alignment=NSTextAlignmentRight;
    _apply=button(studioText(@"用作桌面",@"Use as Desktop"),self,@selector(applyToDesktop:));
    _apply.bordered=NO;
    glass(_apply,8,lagoonAccent());
    _apply.attributedTitle=[[NSAttributedString alloc] initWithString:_apply.title
        attributes:@{NSFontAttributeName:[NSFont systemFontOfSize:13 weight:NSFontWeightSemibold],
                     NSForegroundColorAttributeName:inkColor(.032,.129,.113)}];
    _apply.toolTip=studioText(@"将这个组合用作桌面，保留系统墙纸与锁屏设置。",@"Use this arrangement on your desktop and keep your system wallpaper and Lock Screen settings.");

    _tank=[[BloomPreviewGlass alloc] initWithFrame:NSZeroRect];
    _tank.interactive=YES;
    glass(_tank,14,inkColor(.015,.024,.030));
    _tank.layer.masksToBounds=YES;
    _tank.surface.device=device;
    _tank.surface.pixelFormat=MTLPixelFormatBGRA8Unorm;
    _tank.surface.presentsWithTransaction=NO;
    _tank.surface.opaque=YES;
    _tank.accessibilityElement=YES;
    _tank.accessibilityRole=NSAccessibilityButtonRole;
    _tank.accessibilityLabel=studioText(@"实时鱼缸预览，轻敲缸壁",@"Live aquarium preview, tap the glass");
    _unavailable=label(studioText(@"暂时无法绘制预览",@"Preview unavailable"),14,NSFontWeightMedium,NSColor.labelColor);
    _unavailable.alignment=NSTextAlignmentCenter;
    _unavailable.hidden=YES;
    _hint=label(studioText(@"点击轻敲缸壁 · 移动指针引鱼",@"Click to tap the glass · Move the pointer to attract fish"),11,NSFontWeightRegular,NSColor.secondaryLabelColor);
    _chooseTitle=label(studioText(@"生境",@"Habitats"),15,NSFontWeightSemibold,NSColor.labelColor);
    _habitatBand=studioPicker(@[studioText(@"溪流",@"Streams"),studioText(@"草泽",@"Marsh"),
                                studioText(@"黑水",@"Blackwater"),studioText(@"近海",@"Coastal"),
                                studioText(@"展缸",@"Exhibits")],
                              studioText(@"选择生境",@"Choose habitat"),self,@selector(pickHabitatBand:));
    _habitatBand.segmentDistribution=NSSegmentDistributionFill;
    _habitatBand.selectedSegment=aquarium::habitatBand(_habitat);

    __weak BloomStudio *owner=self;
    _tank.resized=^{ [owner redrawPausedTank]; };
    _tank.pointed=^(CGPoint uv,double speed){ [owner pointAt:uv speed:speed]; };
    _tank.departed=^{ [owner leaveTank]; };
    _tank.tapped=^(CGPoint uv){ [owner tapTankAt:uv]; };
    for(NSView *view in @[_backButton,_title,_details,_status,_apply,_tank,_unavailable,_resume,_hint,_densityControl,_densityLabel,
                         _framingLabel,_framingControl,_illuminationLabel,_illuminationControl,_chooseTitle,_habitatBand])
        [self addSubview:view];
    [self buildSceneTiles];
    [self buildResidents];
    [self layoutStudio];
    [self refreshDraft];
    return self;
}
- (void)returnToLibrary:(id)sender { if(self.back)self.back(); }
- (void)resumePlayback:(id)sender {
    // Previewing a tank must not unfreeze the desktop or the Lock Screen.
    if(_speed!=0.||_previewOnly)return;
    _previewOnly=YES;_resume.hidden=YES;
    [self updatePreviewTimer];[self refreshDraft];
}
- (void)selectDensity:(NSSegmentedControl *)control {
    [self editDraft:_drafts[_habitat] density:control.selectedSegment];
}
- (void)selectFraming:(NSSegmentedControl *)control {
    if(!aquarium::bettaHabitat(_habitat) || control.selectedSegment<0 || control.selectedSegment>=3)return;
    Plan next=_drafts[_habitat];
    next.framing=control.selectedSegment;
    [self editDraft:next];
}
- (void)selectIllumination:(NSSegmentedControl *)control {
    if(!aquarium::bettaHabitat(_habitat) || control.selectedSegment<0 || control.selectedSegment>=3)return;
    Plan next=_drafts[_habitat];
    next.illumination=control.selectedSegment;
    [self editDraft:next];
}
- (void)beginPreview {
    if(!self.window || _activePage)return;
    _activePage=YES;
    NSNotificationCenter *local=NSNotificationCenter.defaultCenter;
    for(NSString *name in @[NSWindowDidChangeOcclusionStateNotification,NSWindowDidMiniaturizeNotification,
                          NSWindowDidDeminiaturizeNotification,NSWindowDidBecomeKeyNotification,NSWindowDidResignKeyNotification])
        [local addObserver:self selector:@selector(presentationChanged:) name:name object:self.window];
    for(NSString *name in @[NSApplicationDidBecomeActiveNotification,NSApplicationDidResignActiveNotification])
        [local addObserver:self selector:@selector(presentationChanged:) name:name object:NSApp];
    [self layoutStudio];
    [self.window makeFirstResponder:_tank];
    [self updatePreviewTimer];
    [self requestStill];
}
- (void)endPreview {
    _activePage=NO;
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [_timer invalidate]; _timer=nil;_previewOnly=NO;
    [self leaveTank];
}
- (void)viewWillMoveToWindow:(NSWindow *)window {
    if(_activePage && window!=self.window)[self endPreview];
    [super viewWillMoveToWindow:window];
}
- (void)layout {
    [super layout];
    [self layoutStudio];
}
- (NSUserDefaults *)studioDefaults { return NSUserDefaults.standardUserDefaults; }

- (void)loadDrafts:(Plan)initial {
    _hasLastApplied=aquarium::valid(initial);
    if(_hasLastApplied)_applied=initial;
    else initial=aquarium::recommended(7); // Coral Lagoon is the first marine exhibit.
    _habitat=initial.habitat;
    if(aquarium::bettaHabitat(_habitat))_appliedDensity=bettaDefaultLevel;
    _recentScape.fill(-1);
    std::array<bool,aquarium::habitatCount> savedDraft{};
    NSUserDefaults *defaults=[self studioDefaults];
    for(int i=0;i<aquarium::habitatCount;i++){
        Plan plan;
        NSData *saved=[defaults dataForKey:draftKey(i)];
        savedDraft[i]=saved.length && saved.length<8192 &&
            aquarium::decode(std::string(static_cast<const char *>(saved.bytes),saved.length),plan) && plan.habitat==i;
        _drafts[i]=savedDraft[i]?plan:(i==_habitat?initial:aquarium::recommended(i));
        NSNumber *level=[defaults objectForKey:columnKey(i)];
        if([level isKindOfClass:NSNumber.class] && level.integerValue>=0 && level.integerValue<=aquarium::studioMaxLevel(i))
            _levels[i]=level.integerValue;
    }
    for(int i=0;i<aquarium::habitatCount;i++){
        if(aquarium::scape(i)!=i)continue;
        int band=aquarium::habitatBand(i);
        if(_recentScape[band]<0)_recentScape[band]=i;
        _layoutForScape[i]=i;
        int solo=aquarium::soloLayout(i);
        if(solo<0 || solo==i)continue;
        NSNumber *remembered=[defaults objectForKey:residentModeKey(i)];
        if([remembered isKindOfClass:NSNumber.class] && (remembered.integerValue==i || remembered.integerValue==solo)){
            _layoutForScape[i]=int(remembered.integerValue);
        } else if((solo==12 || solo==13) && (savedDraft[solo] || _levels[solo]>=0)){
            // Before the two layouts shared a card, a saved solo draft was
            // the only indication that the resident mode had been chosen.
            _layoutForScape[i]=solo;
        }
    }
    _onEntry=_drafts[_habitat];
    _layoutForScape[aquarium::scape(_habitat)]=_habitat;
    _recentScape[aquarium::habitatBand(_habitat)]=aquarium::scape(_habitat);
}

- (void)buildSceneTiles {
    NSMutableArray<StudioTile *> *tiles=[NSMutableArray arrayWithCapacity:aquarium::habitatCount];
    __weak BloomStudio *owner=self;
    for(int i=0;i<aquarium::habitatCount;i++){
        if(aquarium::scape(i)!=i)continue;
        const auto &info=aquarium::habitat(i);
        StudioTile *tile=[[StudioTile alloc] initWithFrame:NSZeroRect];
        tile.title=localized(info.zh,info.en);
        tile.art=studioImage(@"tank",i);
        tile.target=self; tile.action=@selector(pickHabitat:); tile.tag=i;
        tile.bordered=NO;
        [tile setButtonType:NSButtonTypeRadio];
        tile.focusRingType=NSFocusRingTypeExterior;
        tile.toolTip=tile.title;
        tile.navigate=^(int offset){ [owner stepScene:i offset:offset]; };
        [self addSubview:tile];
        [tiles addObject:tile];
    }
    _tiles=tiles;
}

- (void)buildResidents {
    _sidebar=[StudioView new];
    glass(_sidebar,14,inkColor(.078,.102,.113));
    [self addSubview:_sidebar];
    _stockTitle=label(studioText(@"居民",@"Residents"),17,NSFontWeightSemibold,NSColor.labelColor);
    _stockTotal=label(@"",12,NSFontWeightMedium,NSColor.secondaryLabelColor);
    _stockTotal.alignment=NSTextAlignmentRight;
    _stockNote=label(@"",12,NSFontWeightMedium,NSColor.secondaryLabelColor);
    _removeBetta=button(studioText(@"移出斗鱼",@"Remove betta"),self,@selector(clearTank:));
    _residentMode=studioPicker(@[studioText(@"鱼虾",@"Fish & Shrimp"),studioText(@"斗鱼",@"Betta")],
                               studioText(@"选择居民模式",@"Choose residents"),self,@selector(pickResidentMode:));
    _residentMode.toolTip=studioText(@"鱼虾与斗鱼独游各自保存，切换时保留两份草稿。",
                                  @"Switch between fish and shrimp and a solitary betta. Both drafts are kept.");
    _residentMode.accessibilityHelp=_residentMode.toolTip;
    _scroll=[NSScrollView new];
    _scroll.drawsBackground=NO;
    _scroll.hasVerticalScroller=YES;
    _scroll.autohidesScrollers=YES;
    _scroll.scrollerStyle=NSScrollerStyleOverlay;
    _scroll.accessibilityLabel=studioText(@"居民列表",@"Resident list");
    _list=[StudioView new];
    _scroll.documentView=_list;
    _undo=button(studioText(@"撤销",@"Undo"),self,@selector(undoEdit:));
    _undo.keyEquivalent=@"z";
    _undo.keyEquivalentModifierMask=NSEventModifierFlagCommand;
    _suggest=button(studioText(@"推荐组合",@"Suggested"),self,@selector(suggestTank:));
    _actions=[[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:YES];
    _actions.bezelStyle=NSBezelStyleRounded;
    _actions.accessibilityLabel=studioText(@"组合操作",@"Arrangement actions");
    [_actions addItemWithTitle:@""];
    _actions.itemArray.firstObject.image=[NSImage imageWithSystemSymbolName:@"ellipsis" accessibilityDescription:nil];
    _actions.menu.autoenablesItems=NO;
    _clear=[_actions.menu addItemWithTitle:studioText(@"清空鱼缸",@"Clear Tank") action:@selector(clearTank:) keyEquivalent:@""];
    _restore=[_actions.menu addItemWithTitle:studioText(@"恢复上次应用",@"Restore Last Applied") action:@selector(restoreApplied:) keyEquivalent:@""];
    _clear.target=_restore.target=self;
    for(NSView *view in @[_stockTitle,_stockTotal,_stockNote,_removeBetta,_residentMode,_scroll,_undo,_suggest,_actions])
        [_sidebar addSubview:view];

    NSMutableArray<StudioFishRow *> *rows=[NSMutableArray new];
    NSMutableArray<StudioTile *> *bettaTiles=[NSMutableArray new];
    __weak BloomStudio *owner=self;
    for(int i=0;i<aquarium::speciesCount;i++)if(aquarium::available(i)){
        if(aquarium::betta(i)){
            const auto &fish=aquarium::species(i);
            StudioTile *tile=[[StudioTile alloc] initWithFrame:NSZeroRect];
            tile.title=localized(fish.zh,fish.en);
            tile.art=studioImage(@"fish",i);
            tile.fitArt=YES;
            tile.target=self; tile.action=@selector(addFish:); tile.tag=i;
            tile.bordered=NO;
            [tile setButtonType:NSButtonTypeRadio];
            tile.focusRingType=NSFocusRingTypeExterior;
            tile.toolTip=[NSString stringWithFormat:@"%@ · %@\n%@",tile.title,@(fish.latin),localized(fish.moveZh,fish.moveEn)];
            tile.accessibilityHelp=studioText(@"放入这尾斗鱼，替换缸中现有斗鱼。",@"Choose this betta to replace the current fish.");
            int position=int(bettaTiles.count);
            tile.navigationColumns=bettaPortraitColumns;
            tile.navigate=^(int offset){ [owner stepBetta:position offset:offset]; };
            [_list addSubview:tile];
            [bettaTiles addObject:tile];
            continue;
        }
        StudioFishRow *row=[[StudioFishRow alloc] initWithSpecies:i target:self add:@selector(addFish:) remove:@selector(removeFish:)];
        [_list addSubview:row];
        [rows addObject:row];
    }
    _rows=rows;
    _bettaTiles=bettaTiles;
}

- (void)layoutStudio {
    if(!_sidebar)return;
    CGFloat width=NSWidth(self.bounds), height=NSHeight(self.bounds);
    CGFloat margin=width>=875?24:18;
    CGFloat sidebarWidth=std::clamp(width*.295,247.,307.);
    CGFloat sideX=width-margin-sidebarWidth, leftWidth=sideX-margin-18;
    CGFloat top=81., sidebarHeight=height-top-margin;
    const BOOL singleBetta=aquarium::bettaHabitat(_habitat);
    const int scape=aquarium::scape(_habitat);
    const int band=aquarium::habitatBand(_habitat);
    const int solo=aquarium::soloLayout(scape);
    const BOOL paired=solo>=0 && solo!=scape;
    constexpr CGFloat tileGap=7.;
    int sceneCount=0;
    for(StudioTile *tile in _tiles){
        tile.hidden=aquarium::habitatBand(int(tile.tag))!=band;
        if(!tile.hidden)sceneCount++;
    }
    const int columns=std::max(3,sceneCount);
    const CGFloat tileWidth=floor((leftWidth-(columns-1)*tileGap)/columns);
    const CGFloat tileHeight=std::clamp(round((tileWidth-3)*9./16.)+tileCaptionHeight(),76.,109.);
    const CGFloat sceneOffset=60.+(singleBetta?29.:0.);
    _backButton.frame=NSMakeRect(margin-4,20,82,35);
    _title.frame=NSMakeRect(margin+92,10,width-2*margin-359,35);
    _details.frame=NSMakeRect(margin+93,47,width-2*margin-282,18);
    _apply.frame=NSMakeRect(width-margin-143,19,143,33);
    _status.frame=NSMakeRect(width-margin-291,25,134,20);

    CGFloat previewWidth=std::min(leftWidth,floor(std::max(96.,sidebarHeight-10.-sceneOffset-tileHeight)*16./9.));
    CGFloat previewHeight=round(previewWidth*9./16.);
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    _tank.frame=NSMakeRect(margin+(leftWidth-previewWidth)*.5,top,previewWidth,previewHeight);
    [_tank sizeSurface];
    [CATransaction commit];
    _unavailable.frame=NSMakeRect(NSMinX(_tank.frame),NSMidY(_tank.frame)-11,previewWidth,22);
    CGFloat controlsY=NSMaxY(_tank.frame)+10;
    _resume.frame=NSMakeRect(NSMidX(_tank.frame)-67,NSMidY(_tank.frame)-17,134,34);
    const CGFloat densityWidth=246.;
    _hint.stringValue=leftWidth<558?studioText(@"轻敲 · 移动引鱼",@"Tap or move to guide"):
        studioText(@"轻敲缸壁 · 移动指针引鱼",@"Tap the glass or move the pointer to guide fish");
    if(_habitat==4)_hint.stringValue=studioText(@"龙鱼独游",@"Solitary cruise");
    if(singleBetta)_hint.stringValue=studioText(@"独游",@"Solitary swim");
    _hint.frame=NSMakeRect(margin,controlsY+1,leftWidth-densityWidth-78,18);
    _densityLabel.frame=NSMakeRect(margin+leftWidth-densityWidth-64,controlsY+1,62,18);
    _densityControl.frame=NSMakeRect(margin+leftWidth-densityWidth,controlsY-3,densityWidth,25);
    _framingLabel.hidden=_framingControl.hidden=_illuminationLabel.hidden=_illuminationControl.hidden=!singleBetta;
    if(singleBetta){
        CGFloat lane=(leftWidth-14.)*.5;
        CGFloat lightX=margin+lane+14.;
        _framingLabel.frame=NSMakeRect(margin,controlsY+28,52,18);
        _framingControl.frame=NSMakeRect(margin+56,controlsY+24,lane-56,25);
        _illuminationLabel.frame=NSMakeRect(lightX,controlsY+28,52,18);
        _illuminationControl.frame=NSMakeRect(lightX+56,controlsY+24,lane-56,25);
    }
    CGFloat bandWidth=std::min(leftWidth-74.,std::clamp(leftWidth*.76,360.,412.));
    _chooseTitle.frame=NSMakeRect(margin,controlsY+sceneOffset-31,leftWidth-bandWidth-10,23);
    _habitatBand.frame=NSMakeRect(margin+leftWidth-bandWidth,controlsY+sceneOffset-34,bandWidth,27);

    int visible=0;
    for(StudioTile *tile in _tiles){
        if(tile.hidden)continue;
        CGFloat x=margin+visible*(tileWidth+tileGap);
        tile.frame=NSMakeRect(x,controlsY+sceneOffset,tileWidth,tileHeight);
        visible++;
    }

    _sidebar.frame=NSMakeRect(sideX,top,sidebarWidth,sidebarHeight);
    _stockTitle.frame=NSMakeRect(15,14,sidebarWidth-(singleBetta?143:130),22);
    _stockTotal.frame=NSMakeRect(sidebarWidth-114,17,99,20);
    _removeBetta.frame=NSMakeRect(sidebarWidth-123,12,109,25);
    _removeBetta.hidden=!singleBetta;
    _stockTotal.hidden=singleBetta;
    _residentMode.hidden=!paired;
    _residentMode.frame=NSMakeRect(14,39,sidebarWidth-28,24);
    _stockNote.hidden=!paired && !singleBetta;
    _stockNote.stringValue=paired?studioText(@"两份草稿分别保存",@"Drafts saved separately"):
        studioText(@"斗鱼独游",@"Solitary betta");
    _stockNote.frame=NSMakeRect(15,paired?65:40,sidebarWidth-30,17);
    CGFloat toolsY=sidebarHeight-38;
    CGFloat listTop=paired?84.:singleBetta?63.:46.;
    _scroll.frame=NSMakeRect(8,listTop,sidebarWidth-16,toolsY-listTop-6);
    _undo.frame=NSMakeRect(12,toolsY,57,25);
    _suggest.frame=NSMakeRect(sidebarWidth-173,toolsY,104,25);
    _actions.frame=NSMakeRect(sidebarWidth-61,toolsY,48,25);
    [self layoutResidents];
}

- (void)layoutResidents {
    // An overlay scroll thumb floats on top of the document, including
    // during trackpad momentum. Leave its whole lane outside the buttons.
    CGFloat gutter=_scroll.scrollerStyle==NSScrollerStyleOverlay?
        std::max(15.,[NSScroller scrollerWidthForControlSize:NSControlSizeRegular scrollerStyle:NSScrollerStyleOverlay]):0.;
    const CGFloat width=NSWidth(_scroll.contentView.bounds);
    CGFloat y=0;
    const Plan empty=aquarium::emptyPlan(_habitat);
    NSMutableArray<NSView *> *order=[NSMutableArray new];
    const bool singleBetta=aquarium::bettaHabitat(_habitat);
    // Start with the residents of this visit. Adding or removing a fish
    // must not move the next click to a different species.
    for(bool present:{true,false})for(StudioFishRow *row in _rows){
        if(bool(_onEntry.count[row.speciesID])!=present)continue;
        row.hidden=singleBetta || aquarium::eligibility(empty,row.speciesID)!=aquarium::Admission::Yes;
        if(row.hidden)continue;
        row.frame=NSMakeRect(0,y,width-gutter,53);
        row.needsLayout=YES;
        [order addObject:row];
        y+=53;
    }
    for(StudioTile *tile in _bettaTiles)tile.hidden=!singleBetta;
    if(singleBetta){
        constexpr CGFloat inset=4.,gap=7.,minHeight=74.,maxHeight=107.;
        const NSInteger count=NSInteger(_bettaTiles.count);
        const NSInteger rows=(count+bettaPortraitColumns-1)/bettaPortraitColumns;
        const CGFloat gaps=(rows-1)*gap+2*inset;
        const CGFloat visibleHeight=NSHeight(_scroll.contentView.bounds);
        const CGFloat height=std::clamp(floor((visibleHeight-gaps)/rows),minHeight,maxHeight);
        y=rows*height+gaps;
        const CGFloat reserve=y>visibleHeight?gutter:0.;
        const CGFloat portraitWidth=floor((width-reserve-2*inset-gap)/bettaPortraitColumns);
        for(NSInteger i=0;i<count;i++){
            StudioTile *tile=_bettaTiles[i];
            CGFloat x=inset+(i%bettaPortraitColumns)*(portraitWidth+gap);
            CGFloat top=inset+(i/bettaPortraitColumns)*(height+gap);
            tile.frame=NSMakeRect(x,top,portraitWidth,height);
            [order addObject:tile];
        }
    }
    _list.accessibilityChildren=order;
    _list.frame=NSMakeRect(0,0,width,y);
}

- (void)setDesktopActive:(BOOL)active {
    if(_hasApplied==active)return;
    _hasApplied=active;
    [self refreshDraft];
}
- (void)refreshDraft {
    const auto &info=aquarium::habitat(_habitat);
    const Plan &plan=_drafts[_habitat];
    const bool singleBetta=aquarium::bettaHabitat(_habitat);
    const BOOL responds=AquaOptions::interactive(Mode::Studio,_habitat);
    _tank.interactive=responds && (_speed>0. || _previewOnly);
    _tank.accessibilityRole=_tank.interactive?NSAccessibilityButtonRole:NSAccessibilityImageRole;
    _tank.accessibilityLabel=_tank.interactive?studioText(@"实时鱼缸预览，轻敲缸壁",@"Live aquarium preview, tap the glass"):
        studioText(@"实时鱼缸预览",@"Aquarium preview");
    _title.stringValue=localized(info.zh,info.en);
    NSString *water=info.marine?studioText(@"海水",@"Saltwater"):studioText(@"淡水",@"Freshwater");
    _details.stringValue=[NSString stringWithFormat:@"%@  ·  %@  ·  %d °C",water,
                          localized(info.flowZh,info.flowEn),info.celsius];
    _stockTotal.stringValue=[NSString stringWithFormat:studioText(@"%d 只",@"%d in tank"),plan.total()];
    _residentMode.selectedSegment=singleBetta?1:0;
    int highestLevel=aquarium::studioMaxLevel(_habitat);
    NSInteger fallbackDensity=_appliedDensity;
    if(singleBetta && (!_hasLastApplied || _applied.habitat!=_habitat))fallbackDensity=bettaDefaultLevel;
    if(!singleBetta && _hasLastApplied && aquarium::bettaHabitat(_applied.habitat))fallbackDensity=1;
    _density=std::clamp<NSInteger>(_levels[_habitat]<0?fallbackDensity:_levels[_habitat],0,highestLevel);
    if(_densityControl.segmentCount!=highestLevel+1){
        _densityControl.segmentCount=highestLevel+1;
        for(int level=0;level<=highestLevel;level++)
            [_densityControl setLabel:[NSString stringWithFormat:@"%d",432+144*level] forSegment:level];
    }
    _densityControl.selectedSegment=_density;
    _framingControl.selectedSegment=plan.framing;
    _illuminationControl.selectedSegment=plan.illumination;
    bool onDesktop=_hasApplied && plan==_applied && _density==_appliedDensity;
    _status.stringValue=onDesktop?studioText(@"已用作桌面",@"On desktop"):studioText(@"仅预览",@"Preview");
    _status.textColor=onDesktop?lagoonAccent():NSColor.secondaryLabelColor;
    _undo.enabled=!_history[_habitat].empty();
    _clear.enabled=plan.total()>0;
    int currentBetta=aquarium::bettaIn(plan);
    _removeBetta.enabled=currentBetta>=0;
    _restore.enabled=_hasLastApplied && (plan!=_applied || _density!=_appliedDensity);
    _suggest.enabled=plan.count!=aquarium::recommended(_habitat).count;
    for(StudioTile *tile in _tiles)
        tile.state=tile.tag==aquarium::scape(_habitat)?NSControlStateValueOn:NSControlStateValueOff;
    for(StudioTile *tile in _bettaTiles)
        tile.state=tile.tag==currentBetta?NSControlStateValueOn:NSControlStateValueOff;
    for(StudioFishRow *row in _rows)if(!row.hidden)[row updateFromPlan:plan];
    [self requestStill];
}

- (void)selectHabitat:(int)habitat {
    if(habitat<0 || habitat>=aquarium::habitatCount)return;
    if(_habitat==habitat){
        for(StudioTile *tile in _tiles)if(tile.tag==aquarium::scape(habitat))tile.state=NSControlStateValueOn;
        [self requestStill];
        return;
    }
    [self leaveTank];
    _habitat=habitat;
    _onEntry=_drafts[_habitat];
    _cue={};
    int scape=aquarium::scape(habitat), band=aquarium::habitatBand(habitat);
    _layoutForScape[scape]=habitat;
    _recentScape[band]=scape;
    _habitatBand.selectedSegment=band;
    [self layoutStudio];
    [_scroll.contentView scrollToPoint:NSZeroPoint];
    [_scroll reflectScrolledClipView:_scroll.contentView];
    [self refreshDraft];
}
- (void)rememberResidentMode {
    int scape=aquarium::scape(_habitat), solo=aquarium::soloLayout(scape);
    if(solo<0 || solo==scape)return;
    NSUserDefaults *defaults=[self studioDefaults];
    NSString *key=residentModeKey(scape);
    if(![[defaults objectForKey:key] isEqual:@(_habitat)])[defaults setInteger:_habitat forKey:key];
}
- (void)chooseScape:(int)scape {
    if(scape<0 || scape>=aquarium::habitatCount || aquarium::scape(scape)!=scape)return;
    [self selectHabitat:_layoutForScape[scape]];
    [self rememberResidentMode];
}
- (void)pickHabitat:(NSButton *)sender { [self chooseScape:int(sender.tag)]; }
- (void)stepScene:(int)current offset:(int)offset {
    NSMutableArray<StudioTile *> *visible=[NSMutableArray new];
    NSInteger position=NSNotFound;
    for(StudioTile *tile in _tiles)if(!tile.hidden){
        if(tile.tag==aquarium::scape(current))position=NSInteger(visible.count);
        [visible addObject:tile];
    }
    if(position==NSNotFound || position+offset<0 || position+offset>=NSInteger(visible.count))return;
    StudioTile *next=visible[position+offset];
    [self pickHabitat:next];
    [self.window makeFirstResponder:next];
}
- (void)stepBetta:(int)current offset:(int)offset {
    int next=current+offset;
    if(!aquarium::bettaHabitat(_habitat) || next<0 || next>=NSInteger(_bettaTiles.count))return;
    StudioTile *tile=_bettaTiles[next];
    [self addFish:tile];
    [tile scrollRectToVisible:tile.bounds];
    [self.window makeFirstResponder:tile];
}
- (void)pickHabitatBand:(NSSegmentedControl *)sender {
    NSInteger band=sender.selectedSegment;
    if(band>=0 && band<habitatBandCount)[self chooseScape:_recentScape[band]];
}
- (void)pickResidentMode:(NSSegmentedControl *)sender {
    int scape=aquarium::scape(_habitat), solo=aquarium::soloLayout(scape);
    NSInteger mode=sender.selectedSegment;
    if(solo<0 || solo==scape || mode<0 || mode>1)return;
    [self selectHabitat:mode==1?solo:scape];
    [self rememberResidentMode];
}

- (void)saveDraft {
    std::string text=aquarium::encode(_drafts[_habitat]);
    NSData *data=[NSData dataWithBytes:text.data() length:text.size()];
    NSUserDefaults *defaults=[self studioDefaults];
    [defaults setObject:data forKey:draftKey(_habitat)];
    [defaults setInteger:_levels[_habitat] forKey:columnKey(_habitat)];
    [self rememberResidentMode];
}
- (void)editDraft:(const Plan &)plan density:(NSInteger)level {
    const Plan &current=_drafts[_habitat];
    if(level<0 || level>aquarium::studioMaxLevel(_habitat) || plan.habitat!=_habitat ||
       (current==plan && level==_density) || !aquarium::valid(plan))return;
    auto &history=_history[_habitat];
    if(history.size()==32)history.erase(history.begin());
    history.push_back({current,_density});
    _drafts[_habitat]=plan;
    _levels[_habitat]=level;
    [self saveDraft];
    [self refreshDraft];
}
- (void)editDraft:(const Plan &)plan { [self editDraft:plan density:_density]; }
- (void)undoEdit:(id)sender {
    auto &history=_history[_habitat];
    if(history.empty())return;
    _drafts[_habitat]=history.back().plan;
    _levels[_habitat]=history.back().level;
    history.pop_back();
    [self saveDraft];
    [self refreshDraft];
}
+ (void)adjustSavedDensity:(NSInteger)level previous:(NSInteger)previous plan:(Plan)plan {
    if(!aquarium::valid(plan) || level<0 || level>aquarium::studioMaxLevel(plan.habitat))return;
    NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
    NSNumber *saved=[defaults objectForKey:columnKey(plan.habitat)];
    if(![saved isKindOfClass:NSNumber.class] || saved.integerValue!=previous)return;
    NSData *data=[defaults dataForKey:draftKey(plan.habitat)];
    Plan prior;
    if(data.length && data.length<=8192 &&
       aquarium::decode(std::string(static_cast<const char*>(data.bytes),data.length),prior) && prior==plan)
        [defaults setInteger:level forKey:columnKey(plan.habitat)];
}
- (void)adoptDensity:(NSInteger)level forPublishedPlan:(Plan)plan {
    // A change in the library follows an unchanged, previously applied
    // draft. A different work in progress retains its own density.
    if(!aquarium::valid(plan) || level<0 || level>aquarium::studioMaxLevel(plan.habitat))return;
    int h=plan.habitat;
    // The editor may be offscreen while the menu changes several times.
    // Follow the last applied size only when this draft still matches it.
    NSInteger previous=_appliedDensity;
    _appliedDensity=level;
    if(_drafts[h]!=plan || (_levels[h]>=0 && _levels[h]!=previous))return;
    _levels[h]=level;
    [[self studioDefaults] setInteger:level forKey:columnKey(h)];
}
- (void)clearTank:(id)sender {
    Plan next=_drafts[_habitat];
    next.count={};
    [self editDraft:next];
}
- (void)suggestTank:(id)sender {
    Plan next=_drafts[_habitat];
    next.count=aquarium::recommended(_habitat).count;
    [self editDraft:next];
}
- (void)restoreApplied:(id)sender {
    if(!_hasLastApplied)return;
    [self selectHabitat:_applied.habitat];
    [self editDraft:_applied density:_appliedDensity];
}
- (void)addFish:(NSButton *)sender {
    const int id=int(sender.tag);
    if(!aquarium::available(id))return;
    const Plan &current=_drafts[_habitat];
    Plan next=current;
    const int quantity=current.count[id]?1:std::max(1,aquarium::suggestedAdd(current,id));
    if(aquarium::change(next,id,quantity)){ [self editDraft:next]; return; }
    next=current;
    if(quantity>1 && aquarium::change(next,id,1))[self editDraft:next];
}
- (void)removeFish:(NSButton *)sender {
    Plan next=_drafts[_habitat];
    if(aquarium::change(next,int(sender.tag),-1))[self editDraft:next];
}
- (void)applyToDesktop:(id)sender {
    if(!self.applyPlan)return;
    Plan selected=_drafts[_habitat];
    _levels[_habitat]=_density;
    [self saveDraft];
    _appliedDensity=_density;
    _applied=selected;
    _hasApplied=_hasLastApplied=YES;
    self.applyPlan(selected,_density);
    [self refreshDraft];
}

- (void)redrawPausedTank {
    if(!_timer && _activePage)[self requestStill];
}
- (void)pointAt:(CGPoint)uv speed:(double)speed { [_renderer aquariumPointer:uv speed:speed]; }
- (void)leaveTank { [_tank forgetPointer]; [_renderer leaveAquarium]; }
- (void)tapTankAt:(CGPoint)point {
    if(!_tank.interactive)return;
    if(self.playhead && !_previewOnly)_mediaTime=self.playhead();
    _cue.trigger(Mode::Studio,false,_mediaTime,point.x,point.y);
    [self drawPreview];
}
- (void)setPreviewDensity:(NSInteger)level speed:(double)rate light:(float)gain {
    _appliedDensity=std::clamp<NSInteger>(level,0,aquarium::studioMaxLevel(_hasLastApplied?_applied.habitat:_habitat));
    if(rate>0.)_previewOnly=NO;
    _speed=std::isfinite(rate)?std::clamp(rate,0.,2.):1.;
    _light=std::isfinite(gain)?std::clamp(gain,.45f,1.45f):1.f;
    _resume.hidden=(_speed!=0.||_previewOnly);
    _lastFrame=CACurrentMediaTime();
    [self updatePreviewTimer];
    [self refreshDraft];
}
// Menu activation, ordering a window and becoming key are separate events.
// A newly chosen tank needs one frame even if another app keeps focus.
- (BOOL)canPresentPreview {
    return _activePage && self.window.contentView==self && self.window.isVisible &&
           !self.window.isMiniaturized && !NSIsEmptyRect(_tank.bounds);
}
- (BOOL)previewVisible {
    return [self canPresentPreview] && NSApp.isActive && self.window.isKeyWindow &&
           (self.window.occlusionState&NSWindowOcclusionStateVisible);
}
- (void)requestStill {
    if(!_activePage || _pendingStill)return;
    _pendingStill=YES;
    // Wait for the newly installed view's layer transaction to commit. A
    // rapid sequence of choices presents only the most recent selection.
    __weak BloomStudio *owner=self;
    dispatch_async(dispatch_get_main_queue(),^{
        BloomStudio *page=owner;
        if(!page)return;
        page->_pendingStill=NO;
        [page drawPreview];
    });
}
- (void)presentationChanged:(NSNotification *)note {
    if(!self.window.isKeyWindow)[self leaveTank];
    [self updatePreviewTimer];
    if(!_timer)[self requestStill];
}
- (void)updatePreviewTimer {
    if(![self previewVisible] || (_speed==0. && !_previewOnly)){
        [_timer invalidate]; _timer=nil;
        [self leaveTank];
        return;
    }
    if(_timer)return;
    _lastFrame=CACurrentMediaTime();
    __weak BloomStudio *owner=self;
    _timer=[NSTimer timerWithTimeInterval:1./24. repeats:YES block:^(__unused NSTimer *timer){ [owner tickPreview]; }];
    _timer.tolerance=.003;
    [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
}
- (void)tickPreview {
    if(![self previewVisible]){[self updatePreviewTimer];return;}
    double now=CACurrentMediaTime();
    _mediaTime+=std::clamp(now-_lastFrame,0.,.15)*(_previewOnly?1.:_speed);
    _lastFrame=now;
    [self drawPreview];
}
- (void)drawPreview {
    if(![self canPresentPreview])return;
    id<CAMetalDrawable> drawable=[_tank.surface nextDrawable];
    if(!drawable)return;
    if(self.playhead && !_previewOnly)_mediaTime=self.playhead();
    if([self previewVisible])[_tank samplePointerAt:CACurrentMediaTime()];
    _renderer.studioPlan=_drafts[_habitat];
    _renderer.aquariumCue=_cue;
    _renderer.aquariumTime=_mediaTime;
    [_renderer setDensity:_density forMode:Mode::Studio];
    BOOL ok=[_renderer renderTo:drawable.texture drawable:drawable time:float(_mediaTime) mode:Mode::Studio brightness:_light];
    _failedFrames=ok?0:_failedFrames+1;
    _unavailable.hidden=_failedFrames<2;
}
@end
