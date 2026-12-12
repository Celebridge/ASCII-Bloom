#include "Scene.hpp"
#include "Playback.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
int main() {
    Playback a,b;
    auto desk=a.frame(3515.);
    a.present(Stage::Idle,3515.);
    assert(!a.frame(3515.).look.lift);
    assert(a.frame(3516.5).look.lift==1);
    double start=3517.;
    a.present(Stage::Locked,start);
    auto mid=a.frame(start+.21);
    a.present(Stage::Desktop,start+.21);
    assert(mid.look.lift==a.frame(start+.21).look.lift);
    assert(mid.look.quiet==a.frame(start+.21).look.quiet);
    a.wake(start+2.);
    auto pulse=a.frame(start+3.25);
    assert(pulse.look.wake==1.f && pulse.look.quiet==0);
    assert(a.frame(start+5).look.wake==0);
    assert(pulse.seconds==b.frame(start+3.25).seconds);
    a.rate(start+5,0);
    assert(a.frame(start+5).seconds==a.frame(start+55).seconds);
    a.rate(start+55,.5);
    b.sync(a.cursor(start+56),start+56,.5);
    for(int i=0;i<100;i++) assert(a.frame(start+56+i/24.).seconds==b.frame(start+56+i/24.).seconds);
    // Replay the order observed on macOS 27.2.1 without real display sleep.
    Playback screen;
    screen.present(Stage::Desktop,0.);
    assert(!screen.activity(true,false,1.103));
    screen.present(Stage::Locked,1.122);
    assert(!screen.activity(true,true,1.122));
    assert(screen.activity(false,true,1.481));
    assert(!screen.activity(false,true,1.55));
    screen.wake(1.75); // duplicate NSWorkspace event must not restart the pulse
    assert(screen.frame(2.731).look.wake>.9999f);
    assert(screen.frame(4.).look.wake==0.f);
    screen.present(Stage::Desktop,9.709);
    assert(screen.frame(11.5).look.quiet==0.f);
    screen.activity(true,false,12.);
    assert(!screen.activity(false,false,14.));
    assert(screen.frame(15.).look.wake==0.f);
    assert(screen.frame(38.,0).seconds==38.f && screen.frame(38.,10).seconds==8.f);
    puts("suspend/lock/resume trace and duplicate wake suppression OK");
    Scene scene;
    auto original=scene.draw(1920,desk.seconds,Mode::BlackHole);
    for(Atmosphere look: {Atmosphere{1,.6,0,0},Atmosphere{.48,1,0,0},pulse.look}) {
        auto &next=scene.draw(1920,desk.seconds,Mode::BlackHole,look);
        assert(original.size()==next.size());
        int diff=0;
        for(size_t i=0;i<next.size();i++){
            assert(!memcmp(&next[i].position,&original[i].position,3*sizeof(float)));
            diff+=(next[i].position.w!=original[i].position.w);
            if(next[i].position.w==original[i].position.w) assert(!memcmp(&next[i].ink,&original[i].ink,sizeof(next[i].ink)));
        }
        assert(diff>0);
        printf("same time, fixed cells, %d changed marks\n",diff);
    }
    puts("handoff, interrupted fade, sleep pulse, controls OK");
}
