#pragma once
#include <algorithm>
#include <cmath>

namespace lens {
struct Visit { float turn=0, light=0, age=0; };
constexpr double interval=420, duration=36;
inline float ease(double x){
    x=std::clamp(x,0.,1.);
    return float(x*x*(3-2*x));
}
inline Visit orbit(double elapsed){
    if(elapsed<=0 || elapsed>=duration)return {};
    return {float(elapsed/duration),ease(std::min(elapsed,duration-elapsed)/1.7),float(elapsed)};
}
// One monotonic event clock shared by the desktop, lock surface and snapshots.
// Preserve the phase on a quick reversal, even halfway through a rare visit.
class Flight {
    bool locked=false;
    double epoch=-1000, wakeAt=-1000;
    Visit start{};
    double target=0,span=1;
public:
    Visit frame(double now)const{
        double t=now-epoch;
        Visit v{};
        if(t<span || locked){
            float u=ease(t/span);
            v.turn=start.turn+float(target-start.turn)*u;
            v.age=start.age+float(t);
            float bright=start.light+(1-start.light)*ease(t/1.2);
            v.light=bright*(locked?1-.77f*ease((t-span+1.5)/1.5):ease((span-t)/2));
        } else if(t>span+duration) {
            double elapsed=std::fmod(now,interval);
            if(now-elapsed>=epoch+span)v=orbit(elapsed);
        }
        double w=now-wakeAt;
        if(w>=0 && w<3.5){
            float glow=ease(w/1.1)*ease((3.5-w)/1.6);
            if(!v.light)v={.5f,0,float(w)};
            v.light+=glow*(1-v.light);
        }
        return v;
    }
    void present(bool lock,double now){
        if(lock==locked)return;
        start=frame(now);
        if(start.light==0)start.turn=lock?0:.5f;
        locked=lock;epoch=now;wakeAt=-1000;
        double end=lock?.5:1.;
        target=end+std::floor(start.turn-end+.08)+1;
        if(std::abs(start.turn-end-std::round(start.turn-end))<.08)
            target=end+std::round(start.turn-end);
        span=std::max(2.5,std::abs(target-start.turn)*(lock?24:36));
    }
    void wake(double now){if(now-wakeAt>3.5)wakeAt=now;}
};
inline Visit rehearsal(double now){
    now+=100; // start away from a scheduled pass
    Flight flight;
    if(now>=101)flight.present(true,101);
    if(now>=115)flight.wake(115);
    if(now>=119)flight.present(false,119);
    return flight.frame(now);
}
}
