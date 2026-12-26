#pragma once
#include "Tank.hpp"
#include <array>
#include <cmath>

namespace aquarium {
// One reconstruction point per three seconds. The renderer still integrates
// the neighbourhood, current and collision forces; this is not a frame cache.
constexpr int hz=60, stride=3*hz, season=720*hz, overlap=12*hz;
constexpr int blocks=(season+overlap)/stride+1;
constexpr int maxSchool=School::capacity;
struct Pose {
    double x,y,z,yaw,tilt,roll,turn,beat,speed;
    void save(const Fish &f){ *this={f.x,f.y,f.z,f.yaw,f.tilt,f.roll,f.turn,f.beat,f.v}; }
    bool valid()const{
        return abs(x)<1 && abs(y)<.6 && abs(z)<.8 && abs(yaw)<1e6 && abs(tilt)<1 &&
               abs(roll)<1 && abs(turn)<16 && abs(beat)<1e8 && speed>=0 && speed<1.;
    }
    void restore(Fish &f)const{
        f.x=x;f.y=y;f.z=z;f.yaw=yaw;f.tilt=tilt;f.roll=roll;f.turn=turn;f.beat=beat;f.v=speed;
        f.ux=cos(yaw)*cos(tilt);f.uy=sin(tilt);f.uz=sin(yaw)*cos(tilt);
    }
};
struct Checkpoint { Pose fish[maxSchool]; };
static_assert(sizeof(Pose)==9*sizeof(double));
struct Route {
    Checkpoint sample[blocks];
    bool valid(int count)const{
        if(count<=0 || count>maxSchool)return false;
        for(const auto& s:sample)for(int i=0;i<count;i++)if(!s.fish[i].valid())return false;
        return true;
    }
};
struct Cursor {
    int tick=-1;
    School state{};
    void seek(const Route& route,int habitat,int target){
        constexpr double dt=1./hz;
        if(tick<0 || target<tick || target/stride!=tick/stride || state.habitatID!=habitat){
            tick=target/stride*stride;
            state={};state.habitatID=habitat;state.seedTank();
            state.time=tick*dt;
            auto &saved=route.sample[tick/stride];
            for(int n=0;n<state.number;n++)saved.fish[n].restore(state.shoal[n]);
        }
        while(tick<target){state.step(dt);tick++;}
    }
};
inline double arc(double from,double to,double amount,double offset){
    return mix(from,to-offset*tau,amount);
}
inline void blend(School& dest,const School& src,double weight,const Route* route=nullptr){
    for(int i=0;i<dest.number;i++){
        auto &a=dest.shoal[i];const auto& b=src.shoal[i];
        a.x=mix(a.x,b.x,weight);a.y=mix(a.y,b.y,weight);a.z=mix(a.z,b.z,weight);
        // Pick winding numbers once at mid-join. Re-evaluating a shortest
        // arc on each frame flips a fish when two headings pass opposite.
        double yawTurns=0,beatTurns=0;
        if(route){
            constexpr int middle=overlap/(2*stride);
            const auto &first=route->sample[middle].fish[i];
            const auto &last=route->sample[season/stride+middle].fish[i];
            yawTurns=round((last.yaw-first.yaw)/tau);
            beatTurns=round((last.beat-first.beat)/tau);
        }else if(abs(b.beat-a.beat)>100){
            yawTurns=round((b.yaw-a.yaw)/tau);
            beatTurns=round((b.beat-a.beat)/tau);
        }
        a.yaw=arc(a.yaw,b.yaw,weight,yawTurns);a.tilt=mix(a.tilt,b.tilt,weight);
        a.roll=mix(a.roll,b.roll,weight);a.turn=mix(a.turn,b.turn,weight);
        a.beat=arc(a.beat,b.beat,weight,beatTurns);a.v=mix(a.v,b.v,weight);
        a.ux=cos(a.yaw)*cos(a.tilt);a.uy=sin(a.tilt);a.uz=sin(a.yaw)*cos(a.tilt);
    }
}
struct Track {
    Cursor primary,tail;
    void sample(School& out,const Route& route,int habitat,double seconds){
        const double clock=seconds*hz;
        const double local=clock-floor(clock/season)*season;
        const int whole=std::clamp(int(local),0,season-1);
        const double remainder=(local-whole)/hz;
        primary.seek(route,habitat,whole);
        out=primary.state;
        if(remainder>1e-10)out.step(remainder);
        // Run through the seam and introduce the next school gradually,
        // interpolating angles on the circle rather than across a full turn.
        if(local<overlap && (clock>=season || clock<0)){
            tail.seek(route,habitat,season+whole);
            School prior=tail.state;
            if(remainder>1e-10)prior.step(remainder);
            blend(out,prior,1.-fade(0,overlap,local),&route);
        }
        out.time=seconds;
    }
};
}
