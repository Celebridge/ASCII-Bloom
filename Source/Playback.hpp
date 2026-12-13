#pragma once
#include "Mode.h"
#include <algorithm>
#include <cmath>

// All hosts use the same monotonic time origin, including after a re-acquire.
// Nothing in this interface knows about sessions, passwords, or input events.
enum class Stage { Desktop, Idle, Locked };
struct FrameSample { float seconds; Atmosphere look; };
struct Envelope {
    double start=-100, duration=1;
    float from=0, goal=0;
    float at(double now) const {
        double x=std::clamp((now-start)/duration,0.,1.);
        return from+(goal-from)*float(x*x*(3-2*x));
    }
    void move(double now,float next,double span) {
        if(next==goal) return;
        from=at(now); start=now; duration=span; goal=next;
    }
};
class Playback {
    Envelope arc,quiet;
    bool suspended=false;
    double anchor=0, base=0, speed=1, wakeAt=-100;
    double position(double now) const { return base+(now-anchor)*speed; }
public:
    void rate(double now,double multiplier) {
        if(speed==multiplier) return;
        base=position(now); anchor=now; speed=multiplier;
    }
    // Synchronize independent renderers when a user changes speed or pauses.
    void sync(double time,double epoch,double rate) {
        base=time; anchor=epoch; speed=rate;
    }
    double cursor(double now) const { return position(now); }
    void present(Stage stage,double now) {
        arc.move(now,stage==Stage::Idle?1.f:stage==Stage::Locked?.48f:0.f,1.40);
        quiet.move(now,stage==Stage::Locked?1.f:stage==Stage::Idle?.60f:0.f,.85);
    }
    void wake(double now) { if(now-wakeAt>2.5) wakeAt=now; }
    // Some wallpaper hosts only report activity changes on monitor sleep.
    // A covered desktop or picker resuming is not a wake event.
    bool activity(bool stopped,bool atLock,double now) {
        bool resumed=suspended && !stopped && atLock;
        suspended=stopped;
        if(resumed) wake(now);
        return resumed;
    }
    FrameSample frame(double now,double period=orbitSeconds) const {
        const double epoch=speed==0?anchor:now;
        float instant=float(position(now));
        if(period>0) {
            double phase=fmod(position(now),double(period));
            if(phase<0) phase+=period;
            if(period==orbitSeconds) {
                int tick=int(round(phase*orbitTicksPerSecond))%orbitTicks;
                instant=float(tick)/orbitTicksPerSecond;
            } else {
                // Do not round a non-integral cycle to the nearest frame.
                instant=float(phase);
            }
        }
        double p=std::clamp((epoch-wakeAt)/2.5,0.,1.);
        float glow=float(16*p*p*(1-p)*(1-p));
        return {instant,{arc.at(epoch),quiet.at(epoch),glow,float(p)}};
    }
};
