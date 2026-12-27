#pragma once
#include "../AquaOptions.hpp"
#include "Dragon.hpp"
#include "Track.hpp"
#include "Exhibit.hpp"
#include "SpringLight.hpp"
#include "Betta/Chamber.hpp"
#include "Betta/Tour.hpp"
#include <memory>

namespace aquarium {
// Closed-form longitudinal motion keeps the long fish at the same point
// in its turn when switching varieties or recreating a display surface.
struct Cruise {
    // The fish patrols in its own time, even while a pointer crosses the
    // glass. Its lean comes from the bend of the path and its tailbeat.
    template<int W> static void draw(Dragon<W>& fish,double now){
        auto& m=fish.m;
        const double phase=now*tau/12.8;
        m.time=now;
        m.travel=.304+now*(fish.half/12.8)-.083*sin(phase)+.022*sin(.78*now)+.014*sin(1.318*now);
        const double v=m.travel/fish.half+.5*fish.straight/fish.half;
        const double bend=((v-floor(v))*fish.half-fish.straight)/fish.bend;
        const double turning=fade(-.16,.25,bend)*fade(1.26,.81,bend);
        m.aim=m.pitch=m.excite=0;
        m.lean=.117*turning+.027*sin(.81*now);
        m.beat=-.28+tau*(.26*now+1.67*(m.travel-.304)+.046*sin(.89*now));
    }
};

struct Frame {
    const uint8_t *cells;
    int columns,rows;
};
class Painter {
public:
    virtual ~Painter()=default;
    virtual Frame draw(double seconds,AquaOptions options,AquaCue cue,Pointer pointer)=0;
    virtual void setPlan(const Plan&){ }
    virtual void setPlants(const Plants*){ }
    virtual void setReef(const ReefSpace*){ }
    virtual void setExhibit(std::shared_ptr<Exhibit>){ }
    virtual void* river(size_t& size){size=0;return nullptr;}
    virtual bool scenery(const Site*,const Route*){return false;}
};
template<int W> class Solo final:public Painter {
    Dragon<W> fish;
    bool assigned=false;
    int variant=-1;
public:
    Solo(){fish.initialize();}
    void setPlan(const Plan& p) override {assigned=true;variant=dragonIn(p);if(variant>=0)variant-=32;}
    Frame draw(double seconds,AquaOptions options,AquaCue,Pointer) override {
        if(assigned)options.strain=std::max(0,variant);
        if(fish.kind!=options.strain)fish.select(options.strain);
        Cruise::draw(fish,seconds);
        return {fish.render(!assigned||variant>=0),W,rowsFor(W)};
    }
};
template<int W> class Landscape final:public Painter {
    Tank<W> tank;
    Track track;
    Interaction visit;
    const Site *sites=nullptr;
    const Route *route=nullptr;
    std::unique_ptr<RiverLight> skylight;
    int index;
public:
    explicit Landscape(Mode mode):index(int(mode)-int(Mode::Amber)){
        if(index==old)skylight=std::make_unique<RiverLight>(-.046,1.12);
        if(index==garden)skylight=std::make_unique<RiverLight>(.073,1.07);
        if(index==creek)skylight=std::make_unique<RiverLight>(.12,1.12);
    }
    void setPlants(const Plants *plants) override {tank.plants=plants;}
    bool scenery(const Site* background,const Route* checkpoints) override {
        sites=background;route=checkpoints;return sites&&route;
    }
    Frame draw(double seconds,AquaOptions options,AquaCue cue,Pointer pointer) override {
        if(!sites||!route)return {};
        visit.draw(tank,track,*route,index,seconds,cue,pointer);
        tank.detail=options.close(Mode(index+int(Mode::Amber)));
        tank.optics=tank.detail?nullptr:skylight.get();
        if(tank.optics)skylight->trace(seconds*(index==creek?.83:index==old?.35:.59));
        return {tank.render(sites),W,rowsFor(W)};
    }
};
template<int W> class RiverPainter final:public Painter {
    Tank<W> tank;
    Track track;
    Interaction visit;
    const Route *route=nullptr;
    River<W> bed;
    RiverLight illumination;
    uint8_t kind[Tank<W>::N];
public:
    RiverPainter(){
        uint32_t n=60812;
        auto next=[&]{n=1664525u*n+1013904223u;return double(n)/4294967296.;};
        for(auto& g:tank.grain)g=next();
        tank.optics=&illumination;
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
        illumination.trace(seconds);
        return {tank.haoliangFrame(bed,kind),W,rowsFor(W)};
    }
};
// A mixed community and a solo resident see the same water surface.
// The fixed aperture is set up once per habitat, light or grid change.
template<int W> std::unique_ptr<RiverLight> windowLight(int h,const Site* field,int lamp=-1){
    constexpr int H=rowsFor(W);
    const double offset=h==0?-.046:h==1?.12:h==2?.073:h==5?.078:h==6?.137:
                        h==7?-.084:h==8?.216:h==20?.168:h==21?-.054:-.036;
    const double spread=h==2?1.07:h==6?.74:h==8?.87:h==20?1.22:h==21?1.34:1.12;
    const double width=lamp==0?1.6:lamp==1?.68:lamp==2?1.34:1.;
    auto skylight=std::make_unique<RiverLight>(offset*(lamp==1?.76:1.),spread*width);
    if(lamp>=0){
        const float level=lamp==0?.34f:lamp==1?1.43f:1.17f;
        for(auto& wave:skylight->waves)wave.aperture*=level;
    }
    if(h==6 && field){
        // Project the floating leaves back onto the aperture. Only the
        // flooded forest has vegetation crossing the underside of the surface.
        for(int j=0;j<=RiverLight::nz;j++){
            const double z=double(j)/RiverLight::nz;
            int y=int(H*(RiverLight::back-z*RiverLight::foreshorten));
            if(y<0)continue;
            for(int i=0;i<=RiverLight::nx;i++){
                const int x=std::min(W-1,i*W/RiverLight::nx);
                int cover=0;
                for(int dx=-2;dx<=2;dx++)
                    if(field[W*y+std::clamp(x+dx,0,W-1)].tag)cover++;
                skylight->waves[RiverLight::index(i,j)].aperture*=1.f-.164f*cover;
            }
        }
    }
    return skylight;
}
// A custom tank has a mutable stock list and an immutable composition.
// Changing one species does not regenerate the terrain or reset a clock.
template<int W> class Designer final:public Painter {
    static constexpr int H=rowsFor(W);
    Tank<W> tank;
    std::shared_ptr<Exhibit> life;
    const Route *current=nullptr;
    const ReefSpace *reef=nullptr;
    Plan plan{};
    const Site *sites=nullptr;
    struct RiverBed {
        River<W> geometry;
        RiverLight lighting;
        uint8_t kinds[W*H];
    };
    std::unique_ptr<RiverBed> riverbed;
    std::unique_ptr<RiverLight> skylight;
    std::unique_ptr<SpringLight> spring;
    void drawRiver(double seconds){
        auto& a=*riverbed;
        a.lighting.trace(seconds);
        tank.optics=&a.lighting;
        auto luminance=tank.rgb;
        tank.streambed(a.geometry,luminance,a.kinds);
        tank.shoalShadows(luminance,a.kinds);
        // Expand in reverse. Luminance occupies the first third of rgb.
        constexpr float palette[5][3]={{.835f,.965f,1.036f},{.978f,1.f,1.013f},
                                      {.839f,.985f,.905f},{1.f,.91f,.794f},{1.035f,1.02f,.885f}};
        for(int k=W*H-1;k>=0;k--){
            int family=a.kinds[k];double intensity=clip(luminance[k]);
            const auto& tint=palette[family==4?2:family==3?3:0];
            double m=(family?1.25:1.53)*intensity;
            if(!tank.symbol[k])tank.symbol[k]=pick(" .,:;-+=~!rtivoxzn0XW%#",.02+.91*pow(intensity,.7)+.053*tank.grain[k]);
            for(int j=0;j<3;j++)tank.rgb[k*3+j]=m*tint[j];
        }
    }
public:
    void setPlan(const Plan& p)override {plan=p;tank.layout=p.habitat;}
    void setExhibit(std::shared_ptr<Exhibit> shared)override {life=std::move(shared);}
    void setReef(const ReefSpace* shape)override {reef=shape;}
    void setPlants(const Plants *plants)override {tank.plants=plants;}
    void* river(size_t& size)override{
        riverbed=std::make_unique<RiverBed>();
        uint32_t n=60812;
        auto next=[&]{n=1664525u*n+1013904223u;return double(n)/4294967296.;};
        for(auto& v:tank.grain)v=next();
        size=sizeof(riverbed->geometry);
        return &riverbed->geometry;
    }
    bool scenery(const Site* background,const Route* checkpoints)override{
        current=checkpoints;
        if(plan.habitat==3){
            if(!riverbed)return false;
            for(const auto& g:riverbed->geometry.bank.grass)
                if(!(g.h>0 && g.h<2 && abs(g.bx)<2 && abs(g.by)<2 && abs(g.width)<1))return false;
            return true;
        }
        if(sunny(plan.habitat)){
            spring=std::make_unique<SpringLight>(plan.habitat==11);
        }else if(plan.habitat!=4){
            skylight=windowLight<W>(plan.habitat,background);
            tank.optics=skylight.get();
        }
        sites=background;return sites!=nullptr;
    }
    Frame draw(double seconds,AquaOptions,AquaCue cue,Pointer pointer) override{
        if(!sites&&!riverbed)return {};
        if(!life)life=std::make_shared<Exhibit>();
        life->populate(tank,plan,seconds,cue,pointer,current,reef);
        if(riverbed) drawRiver(seconds);
        else if(spring)spring->draw(tank,sites,seconds);
        else {
            if(skylight){
                const auto flow=habitat(plan.habitat).current;
                const double speed=flow==Current::Quiet?.35:flow==Current::Slow?.59:.83;
                skylight->trace(seconds*speed);
            }
            tank.print({sites},plan.habitat);
        }
        if(tank.number)tank.schools();
        life->shrimp(tank,plan,seconds);
        return {tank.packRGB(),W,H};
    }
};
#include "Betta/Portrait.inc"
inline constexpr int backdrop(int id){
    const int h=scape(id);
    return h<=2?h:h==3?6:h==4?-1:h>=14?h:h+2;
}
template<int W> std::unique_ptr<Painter> make(Mode mode,int layout=-1){
    if(mode==Mode::Studio){
        if(layout==4)return std::make_unique<Solo<W>>();
        if(bettaHabitat(layout))return std::make_unique<Portrait<W>>();
        return std::make_unique<Designer<W>>();
    }
    if(mode==Mode::Haoliang)return std::make_unique<RiverPainter<W>>();
    if(mode==Mode::Arowana)return std::make_unique<Solo<W>>();
    return std::make_unique<Landscape<W>>(mode);
}
inline std::unique_ptr<Painter> painter(Mode mode,int width,int layout=-1){
    if(!isAquarium(mode))return {};
    switch(width){
        case 432:return make<432>(mode,layout);
        case 576:return make<576>(mode,layout);
        case 720:return make<720>(mode,layout);
        case 864:return make<864>(mode,layout);
        case 1008:return make<1008>(mode,layout);
        case 1152:return make<1152>(mode,layout);
        default:return {};
    }
}
}
