#define main BloomMain
#import "App.mm"
#undef main
#include <cassert>

@interface RecordingBloom : Bloom
@property(nonatomic,strong) NSMutableArray<NSString *> *packets;
@end
@implementation RecordingBloom
- (void)postPlaybackValues:(NSString *)values { [self.packets addObject:values]; }
@end

static NSMenuItem *findTag(NSMenu *menu,NSInteger tag){
    for(NSMenuItem *item in menu.itemArray){
        if(item.tag==tag)return item;
        if(NSMenuItem *child=findTag(item.submenu,tag))return child;
    }
    return nil;
}

int main(){@autoreleasepool {
    [NSApplication sharedApplication];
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
    for(const auto &spec:catalog){
        select(spec.mode);
        assert([[b valueForKey:@"mode"] intValue]==int(spec.mode));
        assert(fast.state==NSControlStateValueOn && soft.state==NSControlStateValueOn);
        assert(aquariumControls.hidden==!isAquarium(spec.mode));
        assert(varieties.hidden==(spec.mode!=Mode::Arowana));
        for(const auto &other:catalog){
            NSControlStateValue state=other.mode==spec.mode?NSControlStateValueOn:NSControlStateValueOff;
            assert(choice(Choice::Scene,int(other.mode)).state==state);
        }
        if(isAquarium(spec.mode)){
            for(int i=0;i<4;i++){
                NSMenuItem *density=choice(Choice::Density,i);
                assert([density.title intValue]==Density::aquariumColumns(i));
                assert(density.state==(i==1?NSControlStateValueOn:NSControlStateValueOff));
            }
        }
    }

    auto action=[&](AquariumAction command){return choice(Choice::Aquarium,NSInteger(command));};
    NSMenuItem *closeUp=action(AquariumAction::CloseUp), *show=action(AquariumAction::Show);
    NSMenuItem *tap=action(AquariumAction::Tap), *pointer=action(AquariumAction::Pointer);
    select(Mode::Arowana);
    assert(closeUp.hidden && show.hidden && pointer.state==NSControlStateValueOff);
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
    [b change:pointer];
    assert(pointer.state==NSControlStateValueOff);
    select(Mode::Haoliang);
    assert(closeUp.hidden && show.hidden && varieties.hidden && !tap.hidden && !pointer.hidden);
    [b change:choice(Choice::Strain,1)];
    assert(choice(Choice::Strain,2).state==NSControlStateValueOn);
    [b change:tap];
    [b change:pointer];
    assert(pointer.state==NSControlStateValueOn);
    puts("OK: twelve scene choices, independent speed and density, aquarium close-up, display, tap, pointer and variety");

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
