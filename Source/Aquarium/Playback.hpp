#pragma once
#include "../AquaOptions.hpp"
#include "Dragon.hpp"
#include "Track.hpp"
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
                live.tap();knocked=cue.knock;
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

// Closed-form longitudinal motion keeps the long fish at the same point
// in its turn when switching varieties or recreating a display surface.
struct Cruise {
    double last=-1e12,aim=0,lean=0,touch=-1e12;
    template<int W> void draw(Dragon<W>& fish,double now,AquaCue cue,Pointer pointer){
        auto& m=fish.m;
        double dt=clip(now-last,0.,.14);
        if(now<last||now-last>1.){aim=lean=0;touch=-1e12;}
        last=now;
        if(pointer.moved&&pointer.inside&&pointer.speed>2.14&&now-touch>1.64)touch=now;
        const double knock=cue.scene==int(Mode::Arowana)?cue.knock:-1e12;
        double age=now-max(knock,touch);
        const double kick=age<0||age>=8?0.:exp(-age*1.09)*fade(0,.37,age)*fade(8,6,age);
        const double phase=now*tau/12.8;
        const double base=.304+now*(fish.half/12.8);
        m.time=now;
        m.travel=base-.083*sin(phase)+.022*sin(.78*now)+.014*sin(1.318*now)
                     +.124*kick*min(age,3.);
        double u=fract(m.travel/ fish.half+.5*fish.straight/fish.half);
        double bend=(u*fish.half-fish.straight)/fish.bend;
        const double turning=fade(-.16,.25,bend)*fade(1.26,.81,bend);
        double approach=0;
        if(pointer.inside){
            auto head=fish.where(m.travel);
            const double distance=(pointer.x-.5)*ar-head.x;
            const double facing=distance*cos(fish.yawAt(m.travel));
            approach=fade(-.28,.02,facing)*fade(1.08,.11,abs(distance));
        }
        double rise=approach*(.46-pointer.y)*.196;
        aim+=(rise-aim)*min(1.,dt*1.62);
        lean+=(approach-lean)*min(1.,dt*2.38);
        m.aim=aim+.046*kick;m.pitch=1.4*(rise-aim)+.081*kick;
        m.lean=.117*turning+.064*kick+.027*sin(.81*now)+lean*.085;
        m.beat=-.28+tau*(.26*now+1.67*(m.travel-.304)+.046*sin(.89*now));
        m.excite=kick+.14*lean;
    }
    static double fract(double a){return a-floor(a);}
};

struct Frame {
    const uint8_t *cells;
    int columns,rows;
};
class Painter {
public:
    virtual ~Painter()=default;
    virtual Frame draw(double seconds,AquaOptions options,AquaCue cue,Pointer pointer)=0;
    virtual void* river(size_t& size){size=0;return nullptr;}
    virtual bool scenery(const Site*,const Route*){return false;}
};
template<int W> class Solo final:public Painter {
    Dragon<W> fish;
    Cruise cruise;
public:
    Solo(){fish.initialize();}
    Frame draw(double seconds,AquaOptions options,AquaCue cue,Pointer pointer) override {
        if(fish.kind!=options.strain)fish.select(options.strain);
        cruise.draw(fish,seconds,cue,pointer);
        return {fish.render(),W,rowsFor(W)};
    }
};
template<int W> class Landscape final:public Painter {
    Tank<W> tank;
    Track track;
    Interaction visit;
    const Site *sites=nullptr;
    const Route *route=nullptr;
    int index;
public:
    explicit Landscape(Mode mode):index(int(mode)-int(Mode::Amber)){}
    bool scenery(const Site* background,const Route* checkpoints) override {
        sites=background;route=checkpoints;return sites&&route;
    }
    Frame draw(double seconds,AquaOptions options,AquaCue cue,Pointer pointer) override {
        if(!sites||!route)return {};
        visit.draw(tank,track,*route,index,seconds,cue,pointer);
        tank.detail=options.close(Mode(index+int(Mode::Amber)));
        return {tank.render(sites),W,rowsFor(W)};
    }
};
template<int W> class RiverPainter final:public Painter {
    Tank<W> tank;
    Track track;
    Interaction visit;
    const Route *route=nullptr;
    River<W> bed;
    float noise[65536];
    uint8_t kind[Tank<W>::N];
public:
    RiverPainter(){
        uint32_t n=60812;
        auto next=[&]{n=1664525u*n+1013904223u;return double(n)/4294967296.;};
        for(auto& g:tank.grain)g=next();
        n=90384;
        for(auto& g:noise)g=2*next()-1;
    }
    void* river(size_t& size) override {size=sizeof(bed);return &bed;}
    bool scenery(const Site*,const Route* checkpoints) override {
        for(const auto& c:bed.cells)if(c.mark>94||c.shade>3||c.streak>2*W)return false;
        for(const auto& g:bed.bank.grass)
            if(!(g.h>0 && g.h<2 && abs(g.bx)<2 && abs(g.by)<2 && abs(g.width)<1))return false;
        route=checkpoints;return route!=nullptr;
    }
    Frame draw(double seconds,AquaOptions,AquaCue cue,Pointer pointer) override {
        if(!route)return {};
        visit.draw(tank,track,*route,haoliang,seconds,cue,pointer);
        return {tank.haoliangFrame(bed,noise,kind),W,rowsFor(W)};
    }
};
template<int W> std::unique_ptr<Painter> make(Mode mode){
    if(mode==Mode::Haoliang)return std::make_unique<RiverPainter<W>>();
    if(mode==Mode::Arowana)return std::make_unique<Solo<W>>();
    return std::make_unique<Landscape<W>>(mode);
}
inline std::unique_ptr<Painter> painter(Mode mode,int width){
    if(!isAquarium(mode))return {};
    switch(width){
        case 432:return make<432>(mode);
        case 576:return make<576>(mode);
        case 720:return make<720>(mode);
        case 864:return make<864>(mode);
        default:return {};
    }
}
}
