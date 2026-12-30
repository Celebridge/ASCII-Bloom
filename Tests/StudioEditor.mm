#import "Studio.mm"
#import "Controls.mm"
#include "Aquarium/Exhibit.hpp"
#include <cassert>
#include <cstdlib>

// This suite exercises the AppKit state machine in a hidden window.
// Actual Metal drawing is exercised separately by Tests/aquariums.sh.
@implementation Renderer
- (instancetype)initWithDevice:(id<MTLDevice>)device shader:(NSString *)shader { return [super init]; }
- (void)leaveAquarium { }
- (void)aquariumPointer:(CGPoint)uv speed:(double)speed { }
- (void)setDensity:(NSInteger)index forMode:(Mode)mode { }
- (BOOL)renderTo:(id<MTLTexture>)target drawable:(id<CAMetalDrawable>)drawable time:(float)time mode:(Mode)mode brightness:(float)gain {
    assert(false && "An invisible designer must not request a drawable");
    return NO;
}
@end

static NSUserDefaults *editorDefaults;

@interface LayoutStudio : BloomStudio
@property(nonatomic) int saves;
@property(nonatomic) BOOL persistent;
@end
@implementation LayoutStudio
- (NSUserDefaults *)studioDefaults { return editorDefaults; }
- (void)saveDraft {
    self.saves++;
    if(self.persistent)[super saveDraft];
}
- (void)rememberResidentMode {
    if(self.persistent)[super rememberResidentMode];
}
@end

// A menu can put the page onscreen before macOS makes it key. Model the
// ordering without displaying any test windows or stealing desktop focus.
@interface AppearingPanel : BloomControls
@property(nonatomic) BOOL showing;
@end
@implementation AppearingPanel
- (BOOL)isVisible { return self.showing; }
- (BOOL)isKeyWindow { return NO; }
@end

@interface SnapshotStudio : LayoutStudio
@property(nonatomic) int drawn;
@property(nonatomic) int lastTank;
@end
@implementation SnapshotStudio
- (void)drawPreview {
    if(![self canPresentPreview])return;
    self.drawn++;
    self.lastTank=[[self valueForKey:@"habitat"] intValue];
}
@end

static void pumpFrame(){
    const double limit=CACurrentMediaTime()+.3;
    __block bool done=false;
    dispatch_async(dispatch_get_main_queue(),^{done=true;});
    while(!done && CACurrentMediaTime()<limit)
        [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.004]];
    assert(done);
}
static void checkFirstFrame(){
    AppearingPanel *panel=[AppearingPanel new];
    SnapshotStudio *page=[[SnapshotStudio alloc] initWithPlan:aquarium::recommended(9)];
    [panel showEditor:page];
    panel.showing=YES;
    [page beginPreview];pumpFrame();
    assert(page.drawn==1 && page.lastTank==9 && ![page valueForKey:@"timer"]);
    [page selectHabitat:7];[page selectHabitat:9];[page selectHabitat:8];
    pumpFrame();
    assert(page.drawn==2 && page.lastTank==8);
    [page setPreviewDensity:1 speed:0 light:1.];
    [page selectHabitat:0];
    NSSegmentedControl *residents=[page valueForKey:@"residentMode"];
    residents.selectedSegment=1;[page pickResidentMode:residents];
    assert([[page valueForKey:@"habitat"] intValue]==17);
    [page selectHabitat:12];[page selectHabitat:16];
    pumpFrame();
    assert(page.drawn==3 && page.lastTank==16 && ![page valueForKey:@"timer"]);
    [page selectHabitat:7];[panel showLibrary];pumpFrame();
    assert(page.drawn==3);
    panel.showing=NO;[panel close];
    puts("First still drawn without focus, rapid choices coalesced, no hidden preview timer");
}

static void checkGeometry(LayoutStudio *studio, CGFloat width,CGFloat height,NSUInteger scenes) {
    [studio setFrameSize:NSMakeSize(width,height)];
    [studio layoutStudio];
    NSView *body=studio;
    [body layoutSubtreeIfNeeded];
    NSRect tank=[[studio valueForKey:@"tank"] frame];
    NSRect side=[[studio valueForKey:@"sidebar"] frame];
    assert(fabs(NSWidth(tank)*9./16.-NSHeight(tank))<.6);
    assert(NSMaxX(tank)<NSMinX(side));
    assert(NSContainsRect(body.bounds,side));
    NSArray *tiles=[studio valueForKey:@"tiles"];
    NSMutableArray<NSValue *> *frames=[NSMutableArray new];
    NSView *scenePicker=[studio valueForKey:@"habitatBand"];
    for (NSButton *tile in tiles) {
        if(tile.hidden)continue;
        NSRect frame=tile.frame;
        assert(NSContainsRect(body.bounds,frame));
        assert(NSMinY(frame)>NSMaxY(scenePicker.frame) && NSMaxX(frame)<NSMinX(side));
        assert(NSWidth(frame)>=(scenes==5?90:110) && NSHeight(frame)>=76);
        if(frames.count)assert(NSMinY(frame)==NSMinY(frames[0].rectValue));
        for(NSValue *other in frames)assert(!NSIntersectsRect(other.rectValue,frame));
        [frames addObject:[NSValue valueWithRect:frame]];
    }
    assert(frames.count==scenes);
    int layout=[[studio valueForKey:@"habitat"] intValue];
    bool singleBetta=aquarium::bettaHabitat(layout);
    int scape=aquarium::scape(layout), solo=aquarium::soloLayout(scape);
    bool paired=solo>=0 && solo!=scape;
    NSView *residentMode=[studio valueForKey:@"residentMode"];
    NSTextField *title=[studio valueForKey:@"stockTitle"];
    assert(residentMode.hidden==!paired && [title.stringValue isEqualToString:studioText(@"居民",@"Residents")]);
    NSView *framing=[studio valueForKey:@"framingControl"],*illumination=[studio valueForKey:@"illuminationControl"];
    NSView *removeBetta=[studio valueForKey:@"removeBetta"],*undo=[studio valueForKey:@"undo"];
    assert(framing.hidden==!singleBetta && illumination.hidden==!singleBetta && removeBetta.hidden==!singleBetta);
    if(singleBetta){
        assert(NSMinY(framing.frame)>NSMaxY(tank) && NSMinY(illumination.frame)>NSMaxY(tank));
        assert(NSMaxX(framing.frame)<NSMinX(illumination.frame));
        assert(NSMaxY(framing.frame)<NSMinY(scenePicker.frame));
    }
    NSScrollView *scroll=[studio valueForKey:@"scroll"];
    assert(!scroll.hidden && NSMaxY(scroll.frame)<NSMinY(undo.frame));
    if(paired)assert(NSMaxY(residentMode.frame)<NSMinY(scroll.frame));
    if(singleBetta)assert(NSMaxY(removeBetta.frame)<NSMinY(scroll.frame));
    [frames removeAllObjects];
    for(StudioTile *tile in [studio valueForKey:@"bettaTiles"]){
        assert(tile.hidden==!singleBetta);
        if(tile.hidden)continue;
        NSRect frame=tile.frame;
        assert(NSContainsRect(tile.superview.bounds,frame));
        assert(NSWidth(frame)>=98 && NSHeight(frame)>=74);
        if(height>=552)assert(NSMaxY(frame)<=NSHeight(scroll.contentView.bounds));
        for(NSValue *other in frames)assert(!NSIntersectsRect(other.rectValue,frame));
        [frames addObject:[NSValue valueWithRect:frame]];
    }
    assert(frames.count==(singleBetta?8:0));
    const CGFloat usable=NSWidth(scroll.contentView.bounds)-(scroll.scrollerStyle==NSScrollerStyleOverlay?15.:0.);
    for(StudioFishRow *row in [studio valueForKey:@"rows"]){
        bool eligible=aquarium::eligibility(aquarium::emptyPlan(layout),row.speciesID)==aquarium::Admission::Yes;
        assert(row.hidden==(singleBetta || !eligible));
        if(row.hidden)continue;
        NSButton *add=[row valueForKey:@"plus"],*remove=[row valueForKey:@"minus"];
        NSTextField *amount=[row valueForKey:@"count"];
        assert(add.image && remove.image && NSWidth(add.frame)>=24);
        assert(NSMaxX(add.frame)+NSMinX(row.frame)<=usable);
        assert(NSMaxX(remove.frame)<=NSMinX(amount.frame) && NSMaxX(amount.frame)<=NSMinX(add.frame));
    }
}

static StudioFishRow *fish(LayoutStudio *studio,int id){
    for(StudioFishRow *row in [studio valueForKey:@"rows"])if(row.speciesID==id)return row;
    return nil;
}
// Deliver window-local events directly to the preview in a hidden test
// window. No desktop input, application activation, or system preferences.
static void checkCanvasEvents(BloomControls *panel){
    BloomPreviewGlass *glass=[panel valueForKey:@"stage"];
    assert(glass.window==panel && !panel.visible);
    [panel.contentView layoutSubtreeIfNeeded];
    glass.interactive=YES;
    __block aquarium::Pointer pointer{};
    __block CGPoint tap={};
    __block int received=0;
    glass.pointed=^(CGPoint p,double rate){pointer.set(p.x,p.y,rate);received++;};
    glass.departed=^{pointer={};};
    glass.tapped=^(CGPoint p){tap=p;};
    auto event=[&](NSEventType type,double x,double y,double t){
        auto point=[glass convertPoint:NSMakePoint(x*NSWidth(glass.bounds),y*NSHeight(glass.bounds)) toView:nil];
        return [NSEvent mouseEventWithType:type location:point modifierFlags:0 timestamp:t
                            windowNumber:panel.windowNumber context:nil eventNumber:1 clickCount:1 pressure:.5];
    };
    auto design=aquarium::recommended(5);design.count[6]=5;
    aquarium::Exhibit exhibit;
    bool alarmed=false;
    for(int frame=0;frame<110;frame++){
        pointer.moved=false;
        double time=1.+frame/24.;
        double x=frame<48?.31+.003*frame:frame<55?.451+.058*(frame-47):.857;
        for(int j=0;j<6;j++){
            double u=x-.0001*(5-j);
            auto ev=event(frame<48?NSEventTypeMouseMoved:NSEventTypeLeftMouseDragged,u,.35,time-(5-j)*.003);
            if(frame<48)[glass mouseMoved:ev];else [glass mouseDragged:ev];
        }
        int prior=received;
        [glass samplePointerAt:time];
        assert(received==prior+1 && fabs(pointer.x-x)<1.e-6 && fabs(pointer.y-.35)<1.e-6);
        if(frame<48)assert(pointer.speed<.3);
        if(frame==51)assert(pointer.speed>1.08);
        exhibit.update(design,time,{},pointer);
        if(frame<48)assert(exhibit.wakes.size()==0);
        assert(exhibit.wakes.size()<=1);
        if(frame==55)assert(exhibit.wakes.size()==1);
        for(int i=0;i<exhibit.display.count;i++)if(exhibit.display.fish[i].panic>.01)alarmed=true;
    }
    assert(alarmed);
    [glass mouseDown:event(NSEventTypeLeftMouseDown,.72,.26,8.)];
    assert(std::abs(tap.x-.72)<.000001 && std::abs(tap.y-.26)<.000001);
    [glass mouseExited:event(NSEventTypeMouseMoved,1.02,.31,8.031)];
    assert(!pointer.inside);
    [glass mouseEntered:event(NSEventTypeMouseMoved,.06,.93,8.02)];
    [glass samplePointerAt:8.02];assert(pointer.inside && pointer.speed==0);
    [glass mouseExited:event(NSEventTypeMouseMoved,1.02,.31,8.031)];
    puts("Preview received the drag at 24 Hz, raised a single wake, tapped locally, and re-entered without a flick");
}
static void clickPoster(BloomControls *panel,NSView *tile,NSPoint spot,int eventNumber){
    NSPoint point=[tile convertPoint:NSMakePoint(spot.x*NSWidth(tile.bounds),spot.y*NSHeight(tile.bounds)) toView:nil];
    auto event=[&](NSEventType kind){
        return [NSEvent mouseEventWithType:kind location:point modifierFlags:0
            timestamp:CACurrentMediaTime() windowNumber:panel.windowNumber context:nil
            eventNumber:eventNumber clickCount:1 pressure:.5];
    };
    NSEvent *down=event(NSEventTypeLeftMouseDown);
    [NSApp postEvent:event(NSEventTypeLeftMouseUp) atStart:YES];
    [tile mouseDown:down];
}
static void checkNightControls(BloomControls *panel){
    assert(!panel.isVisible && !panel.isEditingTank);
    NSArray<BloomEntry *> *entries=[panel valueForKey:@"entries"];
    NSSegmentedControl *moments=[panel valueForKey:@"moments"];
    NSScrollView *shelf=[panel valueForKey:@"collection"];
    __block NSInteger chosen=0;
    panel.choose=^(NSInteger tag){chosen=tag;};
    int serial=430;
    for(NSSize size:{NSMakeSize(828,552),NSMakeSize(1040,700),NSMakeSize(1280,890)}){
        [panel setContentSize:size];
        [panel.contentView layoutSubtreeIfNeeded];
        assert(entries.count==std::size(libraryOrder));
        for(NSUInteger j=0;j<entries.count;j++){
            Mode m=libraryOrder[j];
            [panel setDensity:1 forMode:m];
            [panel updateMode:m speed:1 light:1 paused:YES native:NO];
            BloomEntry *entry=entries[j];
            assert(entry.tag==choiceTag(Choice::Scene,int(m)));
            assert(entry.state==NSControlStateValueOn && !entry.hidden);
            assert(entry.editor==(m==Mode::Studio));
            assert(NSIntersectsRect(shelf.documentVisibleRect,entry.frame));
            for(BloomEntry *other in entries)if(other!=entry)assert(!NSIntersectsRect(other.frame,entry.frame));
            assert(moments.hidden==!isNocturne(m));
            if(!isNocturne(m))continue;
            assert(moments.segmentCount==3 && NSWidth(moments.frame)>=340);
            chosen=0;
            clickPoster(panel,entry,NSMakePoint(.17,.35),serial++);
            assert(chosen==choiceTag(Choice::Scene,int(m)));
            for(int i=0;i<3;i++){
                assert([moments labelForSegment:i].length>0);
                chosen=0;
                clickPoster(panel,moments,NSMakePoint((i+.5)/3.,.5),serial++);
                assert(chosen==choiceTag(Choice::Moment,i));
            }
        }
    }
    panel.choose=nil;
    puts("OK: 14 sidebar rows, Night Train and three moment buttons at three window sizes");
}
static void pressPosterArrow(StudioTile *tile,unichar arrow){
    NSString *characters=[NSString stringWithCharacters:&arrow length:1];
    NSEvent *key=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0
        timestamp:0 windowNumber:tile.window.windowNumber context:nil characters:characters
        charactersIgnoringModifiers:characters isARepeat:NO keyCode:0];
    [tile keyDown:key];
}
static void checkTileTracking(BloomControls *panel,LayoutStudio *studio) {
    [studio setPreviewDensity:2 speed:1. light:1.];
    [panel showEditor:studio];
    int samples=0,clicks=0,bettaClicks=0;
    for(NSValue *size in @[[NSValue valueWithSize:NSMakeSize(1040,700)],[NSValue valueWithSize:NSMakeSize(828,552)]]){
        [panel setContentSize:size.sizeValue];
        for(int first:{1,2,0,7,4}){
            [studio selectHabitat:first];
            [studio layoutStudio];
            [studio layoutSubtreeIfNeeded];
            NSArray<StudioTile *> *tiles=[studio valueForKey:@"tiles"];
            for(StudioTile *tile in tiles)if(!tile.hidden){
                for(int row=0;row<9;row++)for(int col=0;col<19;col++){
                    NSPoint local=NSMakePoint((col+.5)*NSWidth(tile.bounds)/19,(row+.5)*NSHeight(tile.bounds)/9);
                    NSPoint point=[tile convertPoint:local toView:nil];
                    NSEvent *down=[NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:point modifierFlags:0
                        timestamp:1 windowNumber:panel.windowNumber context:nil eventNumber:1 clickCount:1 pressure:.5];
                    assert([studio hitTest:[tile convertPoint:local toView:studio.superview]]==tile);
                    assert([tile acceptsFirstMouse:down]);
                    assert([tile.cell hitTestForEvent:down inRect:tile.bounds ofView:tile]&NSCellHitTrackableArea);
                    samples++;
                }
                if(size.sizeValue.width==1040){
                    // Send the press to the tile in this test process only.
                    // Every sample starts with a different tank selected.
                    const NSPoint spots[]={{.94,.09},{.09,.92},{.5,.28},{.91,.86},{.5,.95},{.02,.47}};
                    for(NSPoint spot:spots) {
                        int other=first;
                        if(other==tile.tag)for(StudioTile *candidate in tiles)if(!candidate.hidden && candidate!=tile){
                            other=int(candidate.tag);
                            break;
                        }
                        [studio selectHabitat:other];
                        assert(aquarium::scape([[studio valueForKey:@"habitat"] intValue])!=tile.tag);
                        clickPoster(panel,tile,spot,clicks+bettaClicks+1);
                        assert(aquarium::scape([[studio valueForKey:@"habitat"] intValue])==tile.tag);
                        clicks++;
                    }
                }else [tile performClick:nil];
                int selected=[[studio valueForKey:@"habitat"] intValue];
                assert(aquarium::scape(selected)==tile.tag);
                assert([[studio valueForKey:@"tank"] interactive]==(selected!=4 && !aquarium::bettaHabitat(selected)));
                for(StudioTile *other in tiles)assert((other.state==NSControlStateValueOn)==(other==tile));
            }
        }
        [studio selectHabitat:12];
        [[studio valueForKey:@"removeBetta"] performClick:nil];
        NSArray<StudioTile *> *portraits=[studio valueForKey:@"bettaTiles"];
        for(StudioTile *tile in portraits){
            [tile scrollRectToVisible:tile.bounds];
            const NSPoint spot={.91,.86};
            NSPoint local=NSMakePoint(spot.x*NSWidth(tile.bounds),spot.y*NSHeight(tile.bounds));
            assert([studio hitTest:[tile convertPoint:local toView:studio.superview]]==tile);
            assert(tile.state==NSControlStateValueOff);
            clickPoster(panel,tile,spot,clicks+bettaClicks+1);
            assert(tile.state==NSControlStateValueOn);
            bettaClicks++;
        }
        pressPosterArrow(portraits.lastObject,NSUpArrowFunctionKey);
        assert(portraits[portraits.count-3].state==NSControlStateValueOn);
    }
    [studio selectHabitat:20];
    NSArray<StudioTile *> *tiles=[studio valueForKey:@"tiles"];
    for(StudioTile *tile in tiles)if(tile.tag==20)pressPosterArrow(tile,NSRightArrowFunctionKey);
    assert([[studio valueForKey:@"habitat"] intValue]==21);
    [panel showLibrary];
    assert(clicks==102 && samples==5814 && bettaClicks==16);
    printf("All %d tile locations track clicks. %d off-centre presses switched tanks and %d chose bettas.\n",samples,clicks,bettaClicks);
}

static void checkBettaEditor(){
    NSUserDefaults *defaults=editorDefaults;
    LayoutStudio *studio=[[LayoutStudio alloc] initWithPlan:aquarium::emptyPlan(10)];
    NSSegmentedControl *scenes=[studio valueForKey:@"habitatBand"],*density=[studio valueForKey:@"densityControl"];
    NSSegmentedControl *residents=[studio valueForKey:@"residentMode"];
    NSSegmentedControl *framing=[studio valueForKey:@"framingControl"],*illumination=[studio valueForKey:@"illuminationControl"];
    NSButton *remove=[studio valueForKey:@"removeBetta"];
    assert(scenes.segmentCount==5 && scenes.selectedSegment==aquarium::habitatBand(10) && density.segmentCount==6);
    assert([scenes labelForSegment:2].length && !residents.hidden && residents.toolTip.length);
    [studio stepScene:10 offset:-1];
    assert([[studio valueForKey:@"habitat"] intValue]==3 && residents.hidden);
    [studio stepScene:3 offset:1];
    assert([[studio valueForKey:@"habitat"] intValue]==10);
    residents.selectedSegment=1;[studio pickResidentMode:residents];
    assert([[studio valueForKey:@"habitat"] intValue]==12 && density.segmentCount==6 && density.selectedSegment==3);
    assert([density labelForSegment:0].intValue==432 && [density labelForSegment:4].intValue==1008 && [density labelForSegment:5].intValue==1152);
    assert(framing.selectedSegment==1 && illumination.selectedSegment==2 && ![[studio valueForKey:@"tank"] interactive]);
    checkGeometry(studio,1040,700,3);
    checkGeometry(studio,828,552,3);
    checkGeometry(studio,788,505,3);

    NSArray<StudioTile *> *portraits=[studio valueForKey:@"bettaTiles"];
    NSMutableSet<NSNumber *> *tags=[NSMutableSet new];
    int recommended=aquarium::bettaIn(aquarium::recommended(12));
    int selected=0;
    for(StudioTile *tile in portraits){
        assert(aquarium::betta(int(tile.tag)) && tile.title.length && tile.fitArt);
        [tags addObject:@(tile.tag)];
        if(tile.state==NSControlStateValueOn){assert(tile.tag==recommended);selected++;}
    }
    assert(tags.count==8 && selected==1 && remove.enabled);
    __block Plan applied;
    __block NSInteger appliedDensity=-1;
    __block int sends=0;
    studio.applyPlan=^(Plan plan,NSInteger level){applied=plan;appliedDensity=level;sends++;};
    StudioTile *replacement=portraits.firstObject.tag==recommended?portraits[1]:portraits.firstObject;
    [replacement performClick:nil];
    assert(studio.saves==1 && sends==0 && replacement.state==NSControlStateValueOn);
    for(StudioTile *tile in portraits)assert((tile.state==NSControlStateValueOn)==(tile==replacement));
    framing.selectedSegment=2;[studio selectFraming:framing];
    illumination.selectedSegment=0;[studio selectIllumination:illumination];
    density.selectedSegment=5;[studio selectDensity:density];
    assert(studio.saves==4 && sends==0);
    [studio undoEdit:nil];
    assert(density.selectedSegment==3 && framing.selectedSegment==2 && illumination.selectedSegment==0);
    [studio undoEdit:nil];
    assert(illumination.selectedSegment==2 && framing.selectedSegment==2);
    [studio undoEdit:nil];
    assert(framing.selectedSegment==1 && replacement.state==NSControlStateValueOn);
    [studio undoEdit:nil];
    assert(replacement.state==NSControlStateValueOff);

    [replacement performClick:nil];
    framing.selectedSegment=0;[studio selectFraming:framing];
    illumination.selectedSegment=1;[studio selectIllumination:illumination];
    density.selectedSegment=5;[studio selectDensity:density];
    [remove performClick:nil];
    assert(!remove.enabled && framing.selectedSegment==0 && illumination.selectedSegment==1 && density.selectedSegment==5);
    for(StudioTile *tile in portraits)assert(tile.state==NSControlStateValueOff);
    [studio undoEdit:nil];
    assert(remove.enabled && replacement.state==NSControlStateValueOn);
    [studio selectHabitat:13];
    assert(density.selectedSegment==3 && framing.selectedSegment==1 && illumination.selectedSegment==2);
    [studio selectHabitat:12];
    assert(density.selectedSegment==5 && framing.selectedSegment==0 && illumination.selectedSegment==1);
    residents.selectedSegment=0;[studio pickResidentMode:residents];
    assert([[studio valueForKey:@"habitat"] intValue]==10 && density.segmentCount==6 && density.selectedSegment==1);
    assert([[studio valueForKey:@"tank"] interactive]);
    residents.selectedSegment=1;[studio pickResidentMode:residents];
    assert([[studio valueForKey:@"habitat"] intValue]==12 && density.segmentCount==6 && density.selectedSegment==5);
    assert(sends==0);
    [studio applyToDesktop:nil];
    assert(sends==1 && applied.habitat==12 && aquarium::bettaIn(applied)==replacement.tag && applied.total()==1);
    assert(applied.framing==0 && applied.illumination==1 && appliedDensity==5);
    [studio suggestTank:nil];
    assert(framing.selectedSegment==0 && illumination.selectedSegment==1 && replacement.state==NSControlStateValueOff);
    [studio restoreApplied:nil];
    assert(replacement.state==NSControlStateValueOn && density.selectedSegment==5);
    [studio setPreviewDensity:5 speed:0 light:1.];
    [studio resumePlayback:nil];
    assert([[studio valueForKey:@"previewOnly"] boolValue] && ![[studio valueForKey:@"tank"] interactive]);
    assert(sends==1);

    LayoutStudio *published=[[LayoutStudio alloc] initWithPlan:applied];
    [published setDesktopActive:YES];
    [published setPreviewDensity:4 speed:1 light:1.];
    assert([[published valueForKey:@"densityControl"] selectedSegment]==4);
    assert([[[published valueForKey:@"status"] stringValue] isEqualToString:studioText(@"已用作桌面",@"On desktop")]);
    [published selectHabitat:13];
    assert([[published valueForKey:@"densityControl"] selectedSegment]==3);

    std::string text=aquarium::encode(applied);
    NSData *bytes=[NSData dataWithBytes:text.data() length:text.size()];
    [defaults setObject:bytes forKey:draftKey(12)];
    [defaults setInteger:5 forKey:columnKey(12)];
    LayoutStudio *reopened=[[LayoutStudio alloc] initWithPlan:aquarium::recommended(12)];
    assert([[reopened valueForKey:@"framingControl"] selectedSegment]==0);
    assert([[reopened valueForKey:@"illuminationControl"] selectedSegment]==1);
    assert([[reopened valueForKey:@"densityControl"] selectedSegment]==5);
    __block bool restored=false;
    reopened.applyPlan=^(Plan restoredPlan,NSInteger level){restored=restoredPlan==applied && level==5;};
    [reopened applyToDesktop:nil];
    assert(restored);
    [reopened adoptDensity:3 forPublishedPlan:applied];
    [reopened adoptDensity:4 forPublishedPlan:applied];
    [reopened adoptDensity:5 forPublishedPlan:applied];
    [reopened setPreviewDensity:5 speed:1 light:1.];
    assert([[reopened valueForKey:@"densityControl"] selectedSegment]==5);
    auto draft=applied;draft.framing=2;
    [reopened editDraft:draft density:3];
    [reopened adoptDensity:4 forPublishedPlan:applied];
    [reopened setPreviewDensity:4 speed:1 light:1.];
    assert([[reopened valueForKey:@"densityControl"] selectedSegment]==3);
    [defaults removeObjectForKey:draftKey(12)];
    [defaults removeObjectForKey:columnKey(12)];
    puts("Eight betta portraits, replacement, undo, six densities and draft reopening verified");
}

static void checkPackagedArt(LayoutStudio *studio){
    if(!std::getenv("BLOOM_TEST_STUDIO_ART"))return;
    for(StudioTile *tile in [studio valueForKey:@"tiles"])assert(tile.art && tile.art.isValid);
    for(int i=0;i<aquarium::habitatCount;i++)assert(studioImage(@"tank",i).isValid);
    for(int i=0;i<aquarium::speciesCount;i++)if(aquarium::available(i))assert(studioImage(@"fish",i).isValid);
    NSMutableSet<NSData *> *distinct=[NSMutableSet new];
    for(StudioTile *tile in [studio valueForKey:@"bettaTiles"]){
        NSData *image=tile.art.TIFFRepresentation;
        assert(image.length>0);
        [distinct addObject:image];
    }
    assert(distinct.count==8);
    puts("Twenty-two tank images and 49 resident images loaded from the test bundle");
}

static void checkHabitatLibrary(){
    LayoutStudio *studio=[[LayoutStudio alloc] initWithPlan:aquarium::emptyPlan(0)];
    NSArray<StudioTile *> *tiles=[studio valueForKey:@"tiles"];
    NSSegmentedControl *band=[studio valueForKey:@"habitatBand"],*mode=[studio valueForKey:@"residentMode"];
    NSSegmentedControl *density=[studio valueForKey:@"densityControl"];
    NSArray<NSArray<NSNumber *> *> *groups=@[@[@1,@3,@10],@[@2,@5,@11],@[@0,@6],@[@7,@8,@9,@20,@21],@[@4,@14,@15,@16]];
    NSMutableSet<NSString *> *names=[NSMutableSet new];
    __block int sends=0;
    studio.applyPlan=^(__unused Plan p,__unused NSInteger level){sends++;};
    assert(tiles.count==17 && band.segmentCount==NSInteger(groups.count));
    for(int group=0;group<NSInteger(groups.count);group++){
        band.selectedSegment=group;[studio pickHabitatBand:band];
        NSMutableArray<NSNumber *> *visible=[NSMutableArray new];
        for(StudioTile *tile in tiles)if(!tile.hidden){
            [visible addObject:@(tile.tag)];
            [names addObject:tile.title];
        }
        assert([visible isEqualToArray:groups[group]]);
        for(StudioTile *tile in tiles)if(!tile.hidden){
            [tile performClick:nil];
            int layout=[[studio valueForKey:@"habitat"] intValue];
            assert(tile.tag==layout && density.segmentCount==6);
            for(int i=0;i<6;i++)assert([density labelForSegment:i].intValue==432+144*i);
            checkGeometry(studio,1040,700,groups[group].count);
            checkGeometry(studio,828,552,groups[group].count);
            checkGeometry(studio,788,505,groups[group].count);
        }
    }
    assert(names.count==17 && sends==0);
    for(int groupLayout:{0,2,6,10,11}){
        [studio selectHabitat:groupLayout];
        assert(!mode.hidden && mode.selectedSegment==0);
        density.selectedSegment=5;[studio selectDensity:density];
        [studio clearTank:nil];
        assert([[[studio valueForKey:@"stockTotal"] stringValue] hasPrefix:@"0"]);
        mode.selectedSegment=1;[studio pickResidentMode:mode];
        int solo=[[studio valueForKey:@"habitat"] intValue];
        assert(solo==aquarium::soloLayout(groupLayout) && density.selectedSegment==3);
        checkGeometry(studio,788,505,groups[aquarium::habitatBand(solo)].count);
        density.selectedSegment=0;[studio selectDensity:density];
        mode.selectedSegment=0;[studio pickResidentMode:mode];
        assert(density.selectedSegment==5 && [[[studio valueForKey:@"stockTotal"] stringValue] hasPrefix:@"0"]);
        mode.selectedSegment=1;[studio pickResidentMode:mode];
        assert(density.selectedSegment==0 && [[studio valueForKey:@"habitat"] intValue]==solo);
        [studio selectHabitat:4];
        band.selectedSegment=aquarium::habitatBand(solo);[studio pickHabitatBand:band];
        assert([[studio valueForKey:@"habitat"] intValue]==solo);
    }
    assert(sends==0);
    puts("Five habitat bands, 17 unique backgrounds and five pairs of separate resident drafts");
}

static void checkOpenWaterResidents(){
    LayoutStudio *studio=[[LayoutStudio alloc] initWithPlan:aquarium::recommended(20)];
    StudioFishRow *scad=fish(studio,50), *fusilier=fish(studio,51);
    assert(scad && fusilier && !scad.hidden && !fusilier.hidden);
    assert([[scad valueForKey:@"count"] intValue]==48 && [[fusilier valueForKey:@"count"] intValue]==0);
    assert(NSMinY(scad.frame)==0 && NSMinY(fusilier.frame)>0);
    [studio selectHabitat:21];
    assert(!scad.hidden && !fusilier.hidden && [[fusilier valueForKey:@"count"] intValue]==36);
    assert(NSMinY(fusilier.frame)==0 && NSMinY(scad.frame)>0);
    for(int layout:{7,9}){
        [studio selectHabitat:layout];
        assert(scad.hidden && fusilier.hidden);
    }
    [studio selectHabitat:8];
    assert(!scad.hidden && !fusilier.hidden);
    [studio selectHabitat:20];
    __block Plan applied;
    studio.applyPlan=^(Plan p,__unused NSInteger level){applied=p;};
    [studio clearTank:nil];
    const CGFloat previous=NSMinY(fusilier.frame);
    [[fusilier valueForKey:@"plus"] performClick:nil];
    [studio layoutStudio];
    assert(NSMinY(fusilier.frame)==previous);
    [studio applyToDesktop:nil];
    assert(applied.habitat==20 && applied.count[51]>0 && applied.count[50]==0);
    const std::string packet=aquarium::encode(applied);
    assert(packet.size()==110 && packet.compare(0,2,"A3")==0);
    [editorDefaults setObject:[NSData dataWithBytes:packet.data() length:packet.size()] forKey:draftKey(20)];
    LayoutStudio *reopened=[[LayoutStudio alloc] initWithPlan:aquarium::recommended(20)];
    assert([[fish(reopened,51) valueForKey:@"count"] intValue]==applied.count[51]);
    assert(NSMinY(fish(reopened,51).frame)==0);
    [editorDefaults removeObjectForKey:draftKey(20)];
    puts("New coastal fish respect habitat constraints and reopen from an A3 draft");
}

static void checkResidentModeMemory(){
    Plan legacy=aquarium::recommended(12);
    legacy.framing=2;
    std::string packet=aquarium::encode(legacy);
    [editorDefaults setObject:[NSData dataWithBytes:packet.data() length:packet.size()] forKey:draftKey(12)];
    [editorDefaults setInteger:5 forKey:columnKey(12)];
    [editorDefaults setInteger:3 forKey:columnKey(0)];
    auto open=[]{
        LayoutStudio *page=[[LayoutStudio alloc] initWithPlan:aquarium::recommended(7)];
        page.persistent=YES;
        return page;
    };
    LayoutStudio *first=open();
    assert(![editorDefaults objectForKey:residentModeKey(10)]);
    [first chooseScape:10];
    assert([[first valueForKey:@"habitat"] intValue]==12);
    assert([[first valueForKey:@"framingControl"] selectedSegment]==2 && [[first valueForKey:@"densityControl"] selectedSegment]==5);
    NSSegmentedControl *mode=[first valueForKey:@"residentMode"];
    mode.selectedSegment=0;[first pickResidentMode:mode];
    assert([editorDefaults integerForKey:residentModeKey(10)]==10);
    LayoutStudio *second=open();
    [second chooseScape:10];
    assert([[second valueForKey:@"habitat"] intValue]==10);
    mode=[second valueForKey:@"residentMode"];
    mode.selectedSegment=1;[second pickResidentMode:mode];
    assert([[second valueForKey:@"framingControl"] selectedSegment]==2 && [[second valueForKey:@"densityControl"] selectedSegment]==5);
    LayoutStudio *third=open();
    [third chooseScape:10];
    assert([[third valueForKey:@"habitat"] intValue]==12);
    [third chooseScape:0];
    assert([[third valueForKey:@"densityControl"] selectedSegment]==3);
    mode=[third valueForKey:@"residentMode"];
    mode.selectedSegment=1;[third pickResidentMode:mode];
    NSSegmentedControl *density=[third valueForKey:@"densityControl"];
    density.selectedSegment=5;[third selectDensity:density];
    LayoutStudio *fourth=open();
    [fourth chooseScape:0];
    assert([[fourth valueForKey:@"habitat"] intValue]==17 && [[fourth valueForKey:@"densityControl"] selectedSegment]==5);
    mode=[fourth valueForKey:@"residentMode"];
    mode.selectedSegment=0;[fourth pickResidentMode:mode];
    assert([[fourth valueForKey:@"habitat"] intValue]==0 && [[fourth valueForKey:@"densityControl"] selectedSegment]==3);
    for(NSString *key in @[residentModeKey(0),residentModeKey(10),draftKey(12),draftKey(17),columnKey(0),columnKey(12),columnKey(17)])
        [editorDefaults removeObjectForKey:key];
    puts("Resident mode reopens from isolated preferences and preserves legacy betta drafts and old density");
}

int main(){@autoreleasepool {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
    NSString *suite=[@"ASCII-Bloom-StudioEditorTests-" stringByAppendingString:NSUUID.UUID.UUIDString];
    editorDefaults=[[NSUserDefaults alloc] initWithSuiteName:suite];
    checkFirstFrame();
    checkBettaEditor();
    checkHabitatLibrary();
    checkOpenWaterResidents();
    checkResidentModeMemory();
    LayoutStudio *newStudio=[[LayoutStudio alloc] initWithPlan:aquarium::emptyPlan(-1)];
    assert([[newStudio valueForKey:@"habitat"] intValue]==7);
    assert(![[newStudio valueForKey:@"restore"] isEnabled]);
    [newStudio stepScene:7 offset:1];
    assert([[newStudio valueForKey:@"habitat"] intValue]==8);
    [newStudio stepScene:7 offset:-1];
    assert([[newStudio valueForKey:@"habitat"] intValue]==8);
    const Plan initial=aquarium::emptyPlan(0);
    LayoutStudio *studio=[[LayoutStudio alloc] initWithPlan:initial];
    assert(studio && !studio.window);
    assert([[studio valueForKey:@"rows"] count]==41);
    checkGeometry(studio,1040,700,2);
    checkGeometry(studio,828,552,2);
    checkGeometry(studio,788,505,2);
    checkPackagedArt(studio);
    assert([studio.accessibilityLabel isEqualToString:studioText(@"我的鱼缸",@"My Aquarium")]);

    __block Plan applied;
    __block int sends=0;
    __block NSInteger lastDensity=-1;
    studio.applyPlan=^(Plan plan, NSInteger density){applied=plan;lastDensity=density;sends++;};
    StudioFishRow *neon=fish(studio,0), *clown=fish(studio,19);
    assert(neon && clown && clown.hidden);
    NSButton *addNeon=[neon valueForKey:@"plus"], *removeNeon=[neon valueForKey:@"minus"];
    NSButton *addClown=[clown valueForKey:@"plus"];
    assert(addNeon.enabled && !removeNeon.enabled);
    [studio addFish:addNeon];
    assert(studio.saves==1 && removeNeon.enabled && sends==0);
    [studio addFish:addNeon];
    assert(studio.saves==2 && sends==0);
    [studio removeFish:removeNeon];
    [studio applyToDesktop:nil];
    assert(sends==1 && applied.habitat==0 && applied.count[0]==aquarium::species(0).group);
    [studio clearTank:nil];
    [studio applyToDesktop:nil];
    assert(sends==2 && applied.total()==0);
    [studio undoEdit:nil];
    [studio applyToDesktop:nil];
    assert(sends==3 && applied.count[0]==aquarium::species(0).group);

    assert(clown.hidden);
    [studio addFish:addClown];
    [studio applyToDesktop:nil];
    assert(sends==4 && applied.habitat==0 && applied.count[19]==0);
    [studio selectHabitat:7];
    checkGeometry(studio,788,505,5);
    [studio clearTank:nil];
    assert(addClown.enabled && !clown.hidden && neon.hidden);
    [studio addFish:addClown];
    [studio selectHabitat:0];
    [studio applyToDesktop:nil];
    assert(applied.count[0]==aquarium::species(0).group);
    [studio selectHabitat:7];
    [studio applyToDesktop:nil];
    assert(applied.count[19]==2);
    [studio clearTank:nil];
    [studio selectHabitat:0];
    int previousSends=sends;
    [studio restoreApplied:nil];
    assert(sends==previousSends);
    [studio applyToDesktop:nil];
    assert(applied.habitat==7 && applied.count[19]==2);
    [studio selectHabitat:4];
    StudioFishRow *dragon=fish(studio,32);
    [studio layoutSubtreeIfNeeded];
    assert(NSMinY(dragon.frame)==0.);
    [studio undoEdit:nil];
    [studio setPreviewDensity:2 speed:0. light:1.];
    assert(![studio valueForKey:@"timer"]);

    Plan saved=aquarium::emptyPlan(7);
    aquarium::change(saved,19,1);
    std::string text=aquarium::encode(saved);
    NSData *bytes=[NSData dataWithBytes:text.data() length:text.size()];
    [editorDefaults setObject:bytes forKey:draftKey(7)];
    LayoutStudio *reopened=[[LayoutStudio alloc] initWithPlan:aquarium::recommended(7)];
    reopened.applyPlan=studio.applyPlan;
    [reopened applyToDesktop:nil];
    assert(applied==saved && lastDensity==1);
    int sent=sends;
    NSSegmentedControl *selector=[reopened valueForKey:@"densityControl"];
    [reopened selectHabitat:5];
    selector.selectedSegment=3;[reopened selectDensity:selector];
    assert(sends==sent && [[reopened valueForKey:@"density"] integerValue]==3);
    [reopened selectHabitat:7];
    assert(selector.selectedSegment==1);
    [reopened selectHabitat:5];
    assert(selector.selectedSegment==3);
    [reopened undoEdit:nil];
    assert(sends==sent && selector.selectedSegment==1);
    selector.selectedSegment=2;[reopened selectDensity:selector];
    [reopened applyToDesktop:nil];
    assert(applied.habitat==5 && lastDensity==2 && sends==sent+1);
    [reopened setPreviewDensity:2 speed:0 light:1.];
    [reopened resumePlayback:nil];
    assert([[reopened valueForKey:@"previewOnly"] boolValue] && sends==sent+1);
    BloomControls *panel=[BloomControls new];
    assert(panel && !panel.isVisible && !panel.isEditingTank);
    NSView *home=panel.contentView;
    [panel showEditor:studio];
    assert(panel.isEditingTank && studio.window==panel);
    [studio beginPreview];
    assert(![studio valueForKey:@"timer"]);
    __block int returns=0;
    __weak BloomControls *weakPanel=panel;
    studio.back=panel.goBack=^{ returns++; [weakPanel showLibrary]; };
    [studio returnToLibrary:nil];
    assert(!panel.isEditingTank && !studio.window && panel.contentView==home && returns==1);
    [panel showEditor:studio];[panel cancelOperation:nil];
    assert(panel.contentView==home && returns==2);
    assert([panel valueForKey:@"entries"] && [[panel valueForKey:@"entries"] count]==14);
    checkNightControls(panel);
    [panel showEditor:studio];
    NSEvent *key=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0
        timestamp:0 windowNumber:panel.windowNumber context:nil characters:@"\033" charactersIgnoringModifiers:@"\033"
        isARepeat:NO keyCode:53];
    assert([panel performKeyEquivalent:key] && returns==3 && panel.contentView==home);
    [panel showEditor:studio];
    key=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:NSEventModifierFlagCommand
        timestamp:0 windowNumber:panel.windowNumber context:nil characters:@"[" charactersIgnoringModifiers:@"["
        isARepeat:NO keyCode:33];
    assert([panel performKeyEquivalent:key] && returns==4 && panel.contentView==home);
    checkTileTracking(panel,studio);
    checkCanvasEvents(panel);
    [panel close];
    [editorDefaults removePersistentDomainForName:suite];
    puts("OK: one window, two pages; back, Esc, Cmd+[ and separate draft density verified");
    puts("OK: three window sizes, 22 layouts, 41 community residents, eight bettas, water rules and isolated desktop application");
    return 0;
}}
