#pragma once
#include "Track.hpp"
#include "../AquaOptions.hpp"
#include <memory>

namespace aquarium {
struct Pointer {
    double x=0,y=0,speed=0;
    bool inside=false,moved=false;
    void set(double u,double v,double rate){
        if(!(u>=0 && u<=1 && v>=0 && v<=1 && rate>=0 && std::isfinite(rate))){*this={};return;}
        *this={u,v,min(20.,rate),true,true};
    }
};


// A small, temporary branch of the school runs the same neighbour forces
// with extra inputs. When a visit ends, ease back onto the common route.
// This keeps host changes, sparse snapshots and full-rate playback aligned.
struct Interaction {
    School live{};
    bool pending=false;
    double lastPoint=-1e12,knocked=-1e12;
    void draw(School& out,Track& track,const Route& route,int id,double now,
              AquaCue cue,Pointer pointer){
        track.sample(out,route,id,now);
        if(cue.scene!=int(Mode::Amber)+id)cue={};
        if(pointer.inside&&pointer.moved)lastPoint=now;
        if(lastPoint>now)lastPoint=-1e12;
        double show=now-cue.show,knock=now-cue.knock;
        const bool presenting=show>=0 && show<15;
        const bool tapped=knock>=0 && knock<9;
        const bool guided=now-lastPoint<11;
        if(!presenting&&!tapped&&!guided){pending=false;return;}
        if(!pending || live.habitatID!=id || now<live.time || now-live.time>.4){
            double start=now;
            if(presenting)start=min(start,cue.show);
            if(tapped)start=min(start,cue.knock);
            track.sample(live,route,id,start);
            knocked=-1e12;pending=true;
        }
        if(pointer.inside&&pointer.moved)live.point(pointer.x,pointer.y,pointer.speed);
        if(!pointer.inside)live.leave();
        if(presenting)live.showTime=cue.show;
        auto impulse=[&]{
            if(tapped && cue.knock!=knocked && live.time+1e-8>=cue.knock){
                live.tap(cue.x,cue.y);knocked=cue.knock;
            }
        };
        while(live.time+1./hz<=now+1e-9){
            impulse();live.step(1./hz);
        }
        // Interpolate just the displayed fraction; never feed a fractional
        // step back into the fixed-rate simulation.
        impulse();
        School event=live;
        if(now>event.time+1e-8)event.step(now-event.time);
        const double strength=max(presenting?fade(15,8.4,show):0.,
            tapped?fade(9,3,knock):0.,guided?fade(11,6,now-lastPoint):0.);
        blend(out,event,strength);
        out.shy=event.shy;out.retreat=event.retreat;out.wakes=event.wakes;
        out.showTime=presenting?cue.show:-1e12;
        // A finite pulse of faster current. Its derivative stays positive
        // while it returns to the normal drift; the water never snaps back.
        out.extraFlow=presenting && id==creek?3.8*fade(0.,5.,show)*fade(15.,5.,show):0.;
    }
};

// The original Haoliang flock provides the flow for the open-water fish.
// Reconstruct the same neighbour, separation and banking forces; never
// interpolate flat screen positions or jump to a new path when restocking.
inline bool usesSchool(int h){return h==3||h==8||blueWater(h);}
class Passage {
    Track track;
    Interaction visit;
public:
    void append(School& tank,const Route& route,int type,int count,double seconds,
                AquaCue cue,Pointer cursor,const ReefSpace* reef=nullptr){
        if(reef!=track.reef){track.reef=reef;visit={};}
        const bool scad=type==50,fusilier=type==51;
        const double rate=scad?1.028:fusilier?.908:1.;
        // Open on an approach to the headland or a sweep over the
        // channel. Only the starting phase changes, not the flock clock.
        const double phase=scad?165.264:fusilier?344.522:0.;
        // One world-space transform for positions, tangents and inputs.
        // Maintain the apparent size of objects when changing lenses.
        constexpr double k=exhibitEye/shoalEye;
        const auto view=scad?scadView:fusilier?fusilierView:ShoalView{1.,1.,.457};
        const double sx=view.width,sy=view.height,y0=view.centre;
        const auto xInput=[&](double x){return .5+(x-.5)/sx;};
        const auto yInput=[&](double y){return .457+(y-y0)/sy;};
        if(cue.scene!=int(Mode::Studio))cue={};
        cue.scene=int(Mode::Haoliang);
        cue.x=xInput(cue.x);cue.y=yInput(cue.y);
        cue.show=cue.show*rate+phase;cue.knock=cue.knock*rate+phase;
        cursor.x=xInput(cursor.x);cursor.y=yInput(cursor.y);
        School current;
        visit.draw(current,track,route,haoliang,seconds*rate+phase,cue,cursor);
        // 29 is coprime to 72. Small and large shoals alike include both
        // the near and the distant lanes. Extra residents don't displace
        // the old ones in the order, or make a previous fish disappear.
        for(int n=0;n<count&&tank.number<School::capacity;n++){
            const int slot=(29*n+(fusilier?11:0))%current.number;
            auto& f=tank.shoal[tank.number++];
            f=current.shoal[slot];
            f.id=type*79+n;f.type=f.group=type;
            f.z*=k;f.x*=sx;
            f.y=sy*f.y+(centre-y0)*(1.-f.z/exhibitEye);
            f.ux*=sx;f.uy=sy*f.uy-(centre-y0)*f.uz/shoalEye;f.uz*=k;
            const double speed=sqrt(f.ux*f.ux+f.uy*f.uy+f.uz*f.uz);
            f.ux/=speed;f.uy/=speed;f.uz/=speed;
            f.yaw=atan2(f.uz,f.ux);f.tilt=asin(clip(f.uy,-1.,1.));
            f.v*=rate*speed;f.L*=scad?.948:fusilier?1.128:1.;
            f.spread=.35+.31*sin(.94*seconds+f.bias);
        }
    }
};
}
