#define main BloomMain
#import "App.mm"
#undef main
#include <cassert>

@interface RecordingBloom : Bloom
@property(nonatomic,strong) NSMutableArray<NSString *> *packets;
@property(nonatomic,assign) NSUInteger studioRequests;
@property(nonatomic,assign) NSUInteger pushAttempts;
@end
@implementation RecordingBloom
- (void)postPlaybackValues:(NSString *)values { [self.packets addObject:values]; }
- (void)showStudio:(id)sender { self.studioRequests++; }
- (void)pushPlayback { self.pushAttempts++; [super pushPlayback]; }
@end

// Model two overlapping windows without stealing focus from the user.
@interface PanelActivity : NSObject
@property(nonatomic,assign,getter=isKeyWindow) BOOL keyWindow;
@property(nonatomic,assign,getter=isVisible) BOOL visible;
@property(nonatomic,assign,getter=isMiniaturized) BOOL miniaturized;
@property(nonatomic,assign) NSWindowOcclusionState occlusionState;
@end
@implementation PanelActivity @end

static NSMenuItem *findTag(NSMenu *menu,NSInteger tag){
    for(NSMenuItem *item in menu.itemArray){
        if(item.tag==tag)return item;
        if(NSMenuItem *child=findTag(item.submenu,tag))return child;
    }
    return nil;
}

int main(){@autoreleasepool {
    [NSApplication sharedApplication];
    {
        NightOffsets a,b;
        double cursor=10123456.1234;
        for(const auto &scene:catalog)if(isNocturne(scene.mode)){
            for(int i=0;i<3;i++){
                auto previous=a;
                a.seek(scene.mode,cursor,i);
                assert(b.restore(a.record()));
                assert(fabs(b.seconds(scene.mode,cursor)-nightMoments[nightIndex(scene.mode)][i].time)<.0001);
                assert(fabs(b.seconds(scene.mode,cursor+scene.period+.25)-b.seconds(scene.mode,cursor)-.25)<.0001);
                for(const auto &other:catalog)if(isNocturne(other.mode)&&other.mode!=scene.mode)
                    assert(b.seconds(other.mode,cursor)==previous.seconds(other.mode,cursor));
            }
        }
        assert(!b.restore(@[@0,@0,@"string",@0]) && !b.restore(@[@0,@0,@0,@120]));
        assert(!b.restore(@[@0,@0,@(NAN),@0]) && [b.record() isEqual:a.record()]);
        puts("OK: 12 independent nocturne cues, host sync, long uptime and invalid offsets");
    }
    {
        Bloom *player=[Bloom new];
        [player setValue:@YES forKey:@"testing"];
        PanelActivity *panel=[PanelActivity new];
        panel.visible=YES;panel.occlusionState=NSWindowOcclusionStateVisible;
        [player setValue:panel forKey:@"controls"];
        [player refresh];
        assert(![player controlsPreviewActive] && ![player valueForKey:@"timer"]);
        panel.keyWindow=YES;
        [player refresh];
        assert([player controlsPreviewActive] && [player valueForKey:@"timer"]);
        panel.keyWindow=NO; // Still visible behind the editor.
        [player refresh];
        assert(![player controlsPreviewActive] && ![player valueForKey:@"timer"]);
        panel.keyWindow=YES;panel.miniaturized=YES;
        [player refresh];
        assert(![player controlsPreviewActive] && ![player valueForKey:@"timer"]);
        [player setValue:nil forKey:@"controls"];
        puts("OK: an exposed but inactive controls preview does not run a second render timer");
    }
    Bloom *b=[Bloom new];
    [b setValue:@YES forKey:@"testing"];
    [b setValue:@YES forKey:@"native"];
    [b setValue:@6 forKey:@"mode"];
    [b setValue:@6 forKey:@"providerScene"];
    auto live=[NSMutableDictionary dictionary];
    [b setValue:live forKey:@"liveDisplays"];
    DesktopWindow *a=[DesktopWindow new],*c=[DesktopWindow new];
    a.displayNumber=@1; c.displayNumber=@2;
    auto report=[&](int screen,int scene,double age){
        auto msg=[NSString stringWithFormat:@"%d,%d,%.6f",screen,scene,CACurrentMediaTime()-age];
        [b providerLive:[NSNotification notificationWithName:@"unit" object:msg]];
    };
    assert(![b nativeFor:a]);
    report(1,2,0);report(1,6,9);assert(![b nativeFor:a]);
    report(1,6,0);assert([b nativeFor:a] && ![b nativeFor:c]);
    report(2,6,0);assert([b nativeFor:c]);
    live[@1]=@(CACurrentMediaTime()-5);
    [b probeDesktop];assert(![b nativeFor:a] && [b nativeFor:c]);
    report(1,6,0);assert([b nativeFor:a]);
    [b setValue:@2 forKey:@"mode"];assert(![b nativeFor:a]);
    puts("OK: missing, mismatched, stale, active, expiry, recovery, second display, override");

    NSMenu *menu=[b makeStatusMenu];
    auto choice=[&](Choice kind,NSInteger index){
        NSMenuItem *item=findTag(menu,choiceTag(kind,index));
        assert(item);
        return item;
    };
    auto select=[&](Mode scene){[b change:choice(Choice::Scene,int(scene))];};
    NSMenuItem *aquariumControls=[b valueForKey:@"aquariumActions"];
    NSMenuItem *varieties=[b valueForKey:@"strains"];
    NSMenuItem *fast=choice(Choice::Speed,2), *soft=choice(Choice::Light,0);
    [b change:fast];
    [b change:soft];
    for(auto deferred:{Mode::Rain,Mode::Whale,Mode::Snow}){
        assert(!findTag(menu,choiceTag(Choice::Scene,int(deferred))));
        NSMenuItem *stale=[NSMenuItem new];stale.tag=choiceTag(Choice::Scene,int(deferred));
        NSNumber *before=[b valueForKey:@"mode"];
        [b change:stale];
        assert([[b valueForKey:@"mode"] isEqual:before]);
    }
    for(auto mode:libraryOrder){
        const auto &spec=sceneSpec(mode);
        if(spec.mode==Mode::Studio){
            // Until a design is applied, the saved command is inert.
            NSNumber *before=[b valueForKey:@"mode"];
            [b playSavedAquarium:nil];
            assert([[b valueForKey:@"mode"] isEqual:before]);
            assert([b publishStudioPlan:aquarium::recommended(7)]);
        }
        else select(spec.mode);
        assert([[b valueForKey:@"mode"] intValue]==int(spec.mode));
        assert(fast.state==NSControlStateValueOn && soft.state==NSControlStateValueOn);
        assert(aquariumControls.hidden==!isAquarium(spec.mode));
        assert(varieties.hidden==(spec.mode!=Mode::Arowana));
        for(auto other:libraryOrder){
            NSControlStateValue state=other==spec.mode?NSControlStateValueOn:NSControlStateValueOff;
            assert(choice(Choice::Scene,int(other)).state==state);
        }
        if(isAquarium(spec.mode)){
            for(int i=0;i<Density::aquariumLevels;i++){
                NSMenuItem *density=choice(Choice::Density,i);
                assert(!density.hidden && [density.title intValue]==Density::aquariumColumns(i));
                assert(density.state==(i==1?NSControlStateValueOn:NSControlStateValueOff));
            }
        }
    }

    auto action=[&](AquariumAction command){return choice(Choice::Aquarium,NSInteger(command));};
    NSMenuItem *closeUp=action(AquariumAction::CloseUp), *show=action(AquariumAction::Show);
    NSMenuItem *tap=action(AquariumAction::Tap), *pointer=action(AquariumAction::Pointer);
    select(Mode::Arowana);
    assert(closeUp.hidden && show.hidden && pointer.state==NSControlStateValueOff);
    assert(tap.hidden && pointer.hidden && ![b validateMenuItem:pointer] && ![b validateMenuItem:tap]);
    [b change:choice(Choice::Strain,2)];
    assert(choice(Choice::Strain,2).state==NSControlStateValueOn);
    select(Mode::Amber);
    assert(!closeUp.hidden && !show.hidden && [closeUp.title isEqualToString:closeUpTitle(NO)]);
    [b change:closeUp];
    [b change:choice(Choice::Density,3)];
    select(Mode::Creek);
    assert(choice(Choice::Density,1).state==NSControlStateValueOn && [show.title isEqualToString:displayTitle(Mode::Creek)]);
    assert([closeUp.title isEqualToString:closeUpTitle(NO)]);
    select(Mode::Amber);
    assert([closeUp.title isEqualToString:closeUpTitle(YES)] && choice(Choice::Density,3).state==NSControlStateValueOn);
    [b toggle:nil];
    assert(![b validateMenuItem:tap]);
    [b change:show];
    assert([b validateMenuItem:tap] && [closeUp.title isEqualToString:closeUpTitle(NO)]);
    [b change:pointer];
    assert(pointer.state==NSControlStateValueOn);
    select(Mode::Arowana);
    assert(closeUp.hidden && show.hidden && choice(Choice::Strain,2).state==NSControlStateValueOn);
    [b change:pointer]; // ignored in the dragon tank, even for a stale action
    assert(pointer.state==NSControlStateValueOn);
    select(Mode::Haoliang);
    assert(pointer.state==NSControlStateValueOn);
    [b change:pointer];
    assert(pointer.state==NSControlStateValueOff);
    assert(closeUp.hidden && show.hidden && varieties.hidden && !tap.hidden && !pointer.hidden);
    [b change:choice(Choice::Strain,1)];
    assert(choice(Choice::Strain,2).state==NSControlStateValueOn);
    [b change:tap];
    [b change:pointer];
    assert(pointer.state==NSControlStateValueOn);
    puts("OK: fourteen scene choices, no shelved entries, independent speed and density, aquarium controls");

    RecordingBloom *studio=[RecordingBloom new];
    studio.packets=[NSMutableArray new];
    [studio setValue:@YES forKey:@"testing"];
    [studio setValue:@(int(Mode::BlackHole)) forKey:@"mode"];
    NSMenu *studioMenu=[studio makeStatusMenu];
    assert([studioMenu indexOfItemWithTarget:studio andAction:@selector(showStudio:)]>=0);
    NSMenuItem *studioEntry=findTag(studioMenu,choiceTag(Choice::Scene,int(Mode::Studio)));
    NSMenuItem *edit=findTag(studioMenu,aquariumTag(AquariumAction::Edit));
    NSMenuItem *studioTap=findTag(studioMenu,aquariumTag(AquariumAction::Tap));
    NSMenuItem *studioPointer=findTag(studioMenu,aquariumTag(AquariumAction::Pointer));
    NSMenu *aquariumMenu=[(NSMenuItem *)[studio valueForKey:@"aquariums"] submenu];
    NSInteger savedIndex=[aquariumMenu indexOfItemWithTarget:studio andAction:@selector(playSavedAquarium:)];
    assert(savedIndex>=0);
    NSMenuItem *saved=[aquariumMenu itemAtIndex:savedIndex];
    assert(studioEntry && edit.hidden && studioEntry.state==NSControlStateValueOff && ![studio validateMenuItem:saved]);
    [studio change:studioEntry];
    assert(studio.studioRequests==1 && studioEntry.state==NSControlStateValueOff && studio.pushAttempts==0);
    assert([[studio valueForKey:@"mode"] intValue]==int(Mode::BlackHole));

    aquarium::Plan initial=aquarium::recommended(7), published=aquarium::recommended(0);
    std::string code=aquarium::encode(published);
    bool hasPublished=false;
    assert(!code.empty() && restoredStudioPlan(@(code.c_str()),&hasPublished)==published && hasPublished);
    assert(restoredStudioPlan(nil,&hasPublished)==initial && !hasPublished && restoredStudioPlan(@"invalid")==initial);
    assert([studio publishStudioPlan:published]);
    assert(studioEntry.state==NSControlStateValueOn && !edit.hidden && [studio validateMenuItem:studioTap]);
    assert([studio validateMenuItem:saved]);
    [studio change:edit];
    [studio change:studioTap];
    [studio change:studioPointer];
    assert(studio.studioRequests==2 && studioPointer.state==NSControlStateValueOn && studio.packets.count==0);
    [studio change:findTag(studioMenu,choiceTag(Choice::Scene,int(Mode::Amber)))];
    [studio playSavedAquarium:nil];
    [studio observeSystemScene:Mode::Studio selected:YES];
    assert(studioEntry.state==NSControlStateValueOn && studio.studioRequests==2);
    aquarium::Plan invalid=published;
    invalid.count[0]=255;
    assert(![studio publishStudioPlan:invalid]);
    [studio setValue:@NO forKey:@"testing"];
    [studio providerReady:nil];
    assert(studio.packets.count==1);
    NSArray<NSString *> *publishedFields=[studio.packets.lastObject componentsSeparatedByString:@","];
    assert(publishedFields.count==14 && [publishedFields.lastObject isEqualToString:@(code.c_str())]);
    assert(AquaOptions::decode(unsigned(publishedFields[9].integerValue)).pointer);
    [studio setValue:@YES forKey:@"testing"];
    auto portrait=aquarium::recommended(13);
    assert([studio applyPlan:portrait density:5]);
    assert(![studio applyPlan:published density:6]);
    assert(studioTap.hidden&&studioPointer.hidden&&![studio validateMenuItem:studioTap]);
    auto extra=findTag(studioMenu,choiceTag(Choice::Density,5));
    assert(extra && !extra.hidden && extra.title.intValue==1152 && extra.state==NSControlStateValueOn);
    auto studios=[NSMutableDictionary dictionary];
    [studio setValue:studios forKey:@"liveDisplays"];
    auto ack=[&](NSString *suffix){
        auto message=[NSString stringWithFormat:@"1,14,%.6f%@",CACurrentMediaTime(),suffix];
        [studio providerLive:[NSNotification notificationWithName:@"unit" object:message]];
    };
    ack(@"");ack([NSString stringWithFormat:@",5,%s",code.c_str()]);
    ack([NSString stringWithFormat:@",4,%s",aquarium::encode(portrait).c_str()]);
    assert(studios.count==0);
    ack([NSString stringWithFormat:@",5,%s",aquarium::encode(portrait).c_str()]);
    assert(studios.count==1);
    assert([studio applyPlan:published density:5]&&!extra.hidden&&extra.state==NSControlStateValueOn);
    assert([studio applyPlan:published density:3]&&!extra.hidden&&extra.state==NSControlStateValueOff);
    auto cape=aquarium::recommended(20);
    assert([studio applyPlan:cape density:5]);
    [studios removeAllObjects];
    ack([NSString stringWithFormat:@",5,%s",aquarium::encode(published).c_str()]);
    assert(studios.count==0);
    ack([NSString stringWithFormat:@",5,%s",aquarium::encode(cape).c_str()]);
    assert(studios.count==1 && !studioTap.hidden && !studioPointer.hidden);
    puts("OK: Studio editor preserves the desktop, including six levels and A1, A2 and A3 handoffs");

    [b observeSystemScene:Mode::Inkwell selected:YES];
    assert([[b valueForKey:@"mode"] intValue]==int(Mode::Inkwell));
    select(Mode::Haoliang);
    [b observeSystemScene:Mode::Inkwell selected:YES];
    assert([[b valueForKey:@"mode"] intValue]==int(Mode::Haoliang));
    Bloom *reopened=[Bloom new];
    [reopened setValue:@YES forKey:@"testing"];
    [reopened setValue:[b valueForKey:@"lastSystemScene"] forKey:@"lastSystemScene"];
    [reopened setValue:[b valueForKey:@"mode"] forKey:@"mode"];
    [reopened observeSystemScene:Mode::Inkwell selected:YES];
    assert([[reopened valueForKey:@"mode"] intValue]==int(Mode::Haoliang));
    [reopened observeSystemScene:Mode::Arowana selected:YES];
    assert([[reopened valueForKey:@"mode"] intValue]==int(Mode::Arowana));
    [reopened observeSystemScene:Mode::BlackHole selected:NO];
    assert([[reopened valueForKey:@"mode"] intValue]==int(Mode::Arowana));
    [reopened setValue:@(int(Mode::Haoliang)) forKey:@"mode"];
    [reopened observeSystemScene:Mode::Arowana selected:YES];
    assert([[reopened valueForKey:@"mode"] intValue]==int(Mode::Arowana));
    assert(![reopened hasVisibleFallback]);
    puts("OK: initial system assignment, persisted app override, new assignment and deselection");

    RecordingBloom *controller=[RecordingBloom new];
    controller.packets=[NSMutableArray new];
    [controller setValue:@2 forKey:@"speed"];
    [controller pushPlayback];
    [controller providerReady:nil];
    assert(controller.packets.count==2);
    [controller providerReady:nil];
    NSTimer *reply=[controller valueForKey:@"readyReply"];
    assert(reply && controller.packets.count==2);
    [controller providerReady:nil];
    assert([controller valueForKey:@"readyReply"]==reply && controller.packets.count==2);
    [reply fire];
    assert(controller.packets.count==3 && ![controller valueForKey:@"readyReply"]);
    [controller toggle:nil];
    assert([[controller.packets.lastObject componentsSeparatedByString:@","][2] doubleValue]==0.);
    [controller resumeProviderBeforeExit];
    assert(controller.packets.count==5 && [[controller.packets.lastObject componentsSeparatedByString:@","][2] doubleValue]==1.5);
    [controller resumeProviderBeforeExit];
    assert(controller.packets.count==5);
    puts("OK: first provider reply, coalesced follow-up and one resume packet on quit");
}}
