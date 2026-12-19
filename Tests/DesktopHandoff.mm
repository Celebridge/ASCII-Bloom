#define main BloomMain
#import "App.mm"
#undef main
#include <cassert>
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
}}
