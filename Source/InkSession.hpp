#pragma once
#include <algorithm>
#include <cmath>

namespace ink {
constexpr double rinseSeconds=4.2, settled=84.;
enum class Stage { Writing, Hold, Rinse, Clear };
struct Frame {
    float pen=0;      // cut off future strokes at this instant
    float wash=0;     // fraction of real-time rinse

    float pool=0;
    float origin=0; // current phase at water release, shared across hosts
};
class Session {
    Stage stage=Stage::Writing;
    bool away=false;
    double origin=0, last=-1, rate=1, pen=0, rinse=0, pool=0;
    void advance(double now){
        if(last<0)last=now;
        double dt=std::max(0.,now-last); last=std::max(now,last);
        pool=std::fmod(pool+dt*rate,88.);
        if(stage==Stage::Rinse){
            double used=std::min(dt,rinseSeconds-rinse);
            rinse+=used;dt-=used;
            if(rinse>=rinseSeconds){
                pen=0;rinse=0;
                stage=away?Stage::Clear:Stage::Writing;
            }
        }
        if(stage==Stage::Writing){
            pen=std::min(settled,pen+dt*rate);
            if(pen>=settled)stage=Stage::Hold;
        }
    }
public:
    Stage state()const{return stage;}
    bool pending()const{return stage==Stage::Rinse&&!away;}
    bool locked()const{return away;}
    void present(bool locked,double now){
        advance(now);
        if(away==locked)return;
        away=locked;
        // One coalescing slot. No event can restart a rinse or paint over it.
        if(stage==Stage::Rinse)return;
        if(away){
            origin=pool;rinse=0;stage=Stage::Rinse;
        }else{
            pen=0;stage=Stage::Writing;
        }
    }
    void speed(double now,double value){advance(now);rate=value;}
    void hold(double now){
        advance(now);
        if(!away&&stage!=Stage::Rinse){pen=settled;stage=Stage::Hold;}
    }
    Frame frame(double now){
        advance(now);
        return {float(pen),float(rinse/rinseSeconds),float(pool),float(origin)};
    }
};
inline Frame rehearsal(double seconds,double start){
    Session session;
    session.frame(0);
    if(seconds>=.75)session.present(true,start+.75);
    if(seconds>=1.85)session.present(false,start+1.85);
    return session.frame(start+seconds);
}
}
