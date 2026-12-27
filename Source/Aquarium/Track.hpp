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
// A marine route is never separated from the volume that generated it.
// Both live interaction and a newly opened wallpaper use this same pair.
struct ReefCourse {
    static constexpr uint32_t version=0x52464633;
    static_assert(ReefSpace::schoolSize==maxSchool);
    uint32_t format=version;
    int32_t layout=-1;
    ReefSpace obstacles;
    Route path;
    bool valid(int h)const{
        for(const auto& b:obstacles.bridge)
            if(!(abs(b.x)<=.68&&abs(b.y)<=.42&&abs(b.z)<=.61))return false;
        return format==version&&layout==h&&reefRun(h)&&obstacles.sway==ReefSpace::frondReach(h)&&path.valid(maxSchool);
    }
};
struct Cursor {
    int tick=-1;
    School state{};
    void seek(const Route& route,int habitat,int target,const ReefSpace *reef=nullptr){
        constexpr double dt=1./hz;
        if(tick<0 || target<tick || target/stride!=tick/stride || state.habitatID!=habitat || state.reef!=reef){
            tick=target/stride*stride;
            state={};state.habitatID=habitat;state.reef=reef;state.seedTank();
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
        const double dx=a.x-b.x,dy=a.y-b.y,dz=a.z-b.z;
        a.x=mix(a.x,b.x,weight);a.y=mix(a.y,b.y,weight);a.z=mix(a.z,b.z,weight);
        if(dest.reef&&route){
            const auto b=dest.reef->bridge[i];
            const double bow=4.*weight*(1.-weight);
            a.x+=bow*b.x;a.y+=bow*b.y;a.z+=bow*b.z;
        }else if(dest.reef&&weight>0.&&weight<1.){
            // Two unobstructed trajectories may pass on opposite sides
            // of a fan. Test their chord before easing the visitor home.
            double clearance=.42;
            for(double t:{.2,.4,.6,.8}){
                const double z=b.z+t*dz,mag=shoalEye/(shoalEye-z);
                const auto s=dest.reef->read(.5+reefView.width*(b.x+t*dx)*mag/ar,
                                             reefView.centre-reefView.height*(b.y+t*dy)*mag,z*exhibitEye/shoalEye);
                clearance=min(clearance,s.gap);
            }
            const double crossing=fade(.223,.082,clearance)*fade(.052,.25,sqrt(dx*dx+dy*dy+dz*dz));
            const double bow=4.*weight*(1.-weight)*crossing;
            a.x*=1.-.58*bow;
            a.y+=(.044-.19*a.y)*bow;
        }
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
    const ReefSpace *reef=nullptr;
    void sample(School& out,const Route& route,int habitat,double seconds){
        const double clock=seconds*hz;
        const double local=clock-floor(clock/season)*season;
        const int whole=std::clamp(int(local),0,season-1);
        const double remainder=(local-whole)/hz;
        primary.seek(route,habitat,whole,reef);
        out=primary.state;
        if(remainder>1e-10)out.step(remainder);
        // Run through the seam and introduce the next school gradually,
        // interpolating angles on the circle rather than across a full turn.
        if(local<overlap && (clock>=season || clock<0)){
            tail.seek(route,habitat,season+whole,reef);
            School prior=tail.state;
            if(remainder>1e-10)prior.step(remainder);
            blend(out,prior,1.-fade(0,overlap,local),&route);
        }
        out.time=seconds;
    }
};
}
