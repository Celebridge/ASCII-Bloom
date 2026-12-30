#include "Scene.hpp"
#include "Playback.hpp"
#include "Ninth.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
static void checkCadence(){
    ninth::Passage visitor;
    auto count=[&](double from, int frames, Mode mode, double rate, bool desktop){
        ninth::Cadence c;
        int n=0;
        for(int i=0;i<frames;i++){
            double stamp=from+i/24.+.0028*std::sin(.71*i);
            n+=c.due(stamp,mode,rate,desktop,visitor);
        }
        return n;
    };
    auto scene=Mode::Starry;
    assert(count(0,240,scene,.5,true)==120);
    assert(count(0,240,scene,1,true)==240);
    assert(count(0,240,scene,1.5,true)==240);
    assert(count(0,240,scene,.5,false)==240);
    for(auto mode:{Mode::Sunrise,Mode::Kanagawa}){
        assert(count(0,240,mode,.5,true)==120);
        assert(count(0,240,mode,1,true)==240);
        assert(count(0,240,mode,.5,false)==240);
    }
    for(bool desktop:{true,false})for(double speed:{.5,1.,1.5}){
        ninth::Cadence orbit;
        Playback clock;
        clock.sync(0,0,speed);
        for(int i=0;i<=768;i++){
            double now=i/24.;
            assert(orbit.due(now,Mode::BlackHole,speed,desktop,visitor));
            int expected=(i*int(2*speed))%orbitTicks;
            assert(clock.frame(now).seconds==float(expected)/orbitTicksPerSecond);
        }
    }
    for(auto m:{Mode::Inkwell,Mode::Dragons,Mode::Crane,Mode::Amber,Mode::Creek,Mode::Garden,Mode::Arowana,Mode::Haoliang,Mode::Studio,Mode::Rain,Mode::Train,Mode::Whale,Mode::Snow})
        for(double speed:{.5,1.,1.5})assert(count(0,240,m,speed,true)==240);
    ninth::Cadence clock;
    assert(clock.due(20,scene,.5,true,visitor));
    assert(!clock.due(20.04,scene,.5,true,visitor));
    visitor.present(Stage::Locked,20.05);
    assert(clock.due(20.06,scene,.5,true,visitor));
    assert(count(20.1,240,scene,.5,true)==240);
    visitor.present(Stage::Desktop,31);
    assert(count(31,24*26,scene,.5,true)==24*26);
    assert(count(58,240,scene,.5,true)==120);
    clock.wake(70);
    for(int i=0;i<60;i++)assert(clock.due(70+i/24.,scene,.5,true,visitor));
    assert(clock.due(72.5,scene,.5,true,visitor));
    assert(!clock.due(72.54,scene,.5,true,visitor));
    assert(clock.due(130,scene,.5,true,visitor));
    assert(!clock.due(130.04,scene,.5,true,visitor));
    puts("Orbit 24 Hz at all speeds, 768 half-speed phases in 32 s, quiet half-speed paintings 12 Hz OK");
}

int main() {
    checkCadence();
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
