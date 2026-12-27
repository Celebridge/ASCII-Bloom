#pragma once
#include <cmath>
#include <algorithm>

// Integrate movement in units of display heights. Very fast event sources
// (a trackpad, for example) must not make small tremors into escape cues.
namespace aquarium {
struct GlassInput {
    double u=0.,v=0.,previousU=0.,previousV=0.,last=-1.,speed=0.;
    bool inside=false,dirty=false;
    void clear(){*this={};}
    void observe(double x,double y){
        if(!(x>=0. && x<=1. && y>=0. && y<=1.)){clear();return;}
        if(!inside || x!=u || y!=v)dirty=true;
        u=x;v=y;inside=true;
    }
    bool sample(double now,double aspect){
        if(!inside || !(aspect>0.) || !std::isfinite(now))return false;
        const double dt=now-last;
        if(last<0. || dt<0. || dt>.25){
            speed=0.;
        } else {
            if(dt<.008)return false;
            const double raw=std::hypot((u-previousU)*aspect,v-previousV)/dt;
            speed+=(std::min(12.,raw)-speed)*(1.-std::exp(-dt/.039));
        }
        last=now;previousU=u;previousV=v;
        const bool changed=dirty;
        dirty=false;return changed;
    }
};
}
