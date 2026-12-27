#include "Aquarium/Exhibit.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <tuple>

using namespace aquarium;
using Point=Exhibit::Point;
constexpr double start=30.;
constexpr double tick=1./60;

static Plan stoneMeadow(){
    auto p=emptyPlan(5);
    p.count[6]=5;p.count[7]=3;p.count[10]=7;p.count[11]=8;p.count[30]=5;p.count[35]=3;
    assert(valid(p));
    return p;
}

static void pointerScript(double t,Pointer& p,AquaCue& cue){
    p.moved=false;
    if(t>=2. && t<4.5)p.set(.26+.104*(t-2.),.39-.04*(t-2.)/2.5,.19);
    else if(t>=4.5&&t<5.2){return;}
    else if(t>=5.2&&t<5.44)p.set(.52+1.5*(t-5.20),.36+.10*(t-5.20),2.67);
    else if(t>=5.44&&t<5.71)p.set(.88-2.3*(t-5.44),.384-.12*(t-5.44),4.09);
    else if(t>=5.71&&t<6.20)p.set(.259+.21*(t-5.71),.351+.14*(t-5.71),.4);
    else if(t>=9.02&&t<10.44)p.set(.49+.09*(t-9.02),.37+.04*(t-9.02),.17);
    else p={};
    if(t>=10.50&&t<10.50+tick*.5)cue.trigger(Mode::Studio,false,start+10.5);
}

static Point p(const Fish& f){return {f.x,f.y,f.z};}
static auto motion(const Fish& f){
    return std::tie(f.id,f.x,f.y,f.z,f.yaw,f.tilt,f.roll,f.v,f.panic,f.beat,f.turn,f.spread);
}
static const Fish& find(const School& tank,int key){
    for(int i=0;i<tank.number;i++)if(tank.shoal[i].id==key)return tank.shoal[i];
    assert(false);
    return tank.shoal[0];
}
static void same(const School& a,const School& b){
    assert(a.number==b.number);
    for(int i=0;i<a.number;i++)assert(motion(a.shoal[i])==motion(b.shoal[i]));
}
static double distance(const School& a,const School& b){
    double d=0;
    for(int i=0;i<a.number;i++)d+=(p(a.shoal[i])-p(b.shoal[i])).length();
    return d/a.number;
}

static void checkSwimming(const Plan& plan){
    Exhibit visited,quiet;
    auto view=std::make_unique<Tank<864>>(),still=std::make_unique<Tank<864>>();
    School previous{};
    Pointer pointer{};
    AquaCue cue{};
    std::array<Point,maxAnimals> velocity{};
    std::array<double,speciesCount> highestSpeed{},alarm{};
    double highestYaw=0,highestAcceleration=0,nearestApproach=0;
    double earliest=30.,latest=0;
    for(int frame=0;frame<=24*hz;frame++){
        const double t=frame*tick,time=start+t;
        pointerScript(t,pointer,cue);
        visited.populate(*view,plan,time,cue,pointer);
        quiet.populate(*still,plan,time,{},{});
        if(frame==0)assert(view->number==(plan.habitat==5?28:plan.total()));
        if(t<2.)same(*view,*still);
        if(t>=5.6&&t<5.75){
            // The return sweep does not carry the glass ripple along with it.
            assert(view->wakes.size()==1);
            assert(view->wakes[0].born==start+5.2 && view->wakes[0].x==.52);
        }
        if(frame==int(8.9*hz)&&plan.habitat==5)assert(distance(*view,*still)<.14);
        if(frame==18*hz&&plan.habitat==5)assert(distance(*view,*still)<.012);
        if(frame==24*hz)same(*view,*still);
        for(int i=0;i<view->number;i++){
            const auto& f=view->shoal[i];const auto& old=previous.shoal[i];
            const auto visible=Exhibit::toScreen(p(f));
            assert(visible.x>.047&&visible.x<.953&&visible.y>.067&&visible.y<.953);
            if(f.type==7||f.type==8||f.type==26)assert(visible.y>.755);
            if(frame>0){
                const auto v=(p(f)-p(old))*hz;
                const double speed=v.length();
                const Point heading{f.ux,f.uy,f.uz};
                assert(speed<.57);
                if(speed>.02)assert(v.dot(heading)>.56*speed);
                if(frame>1){
                    const double acceleration=((v-velocity[i])*hz).length();
                    assert(acceleration<2.45);
                    highestAcceleration=max(highestAcceleration,acceleration);
                }
                const double yaw=abs(remainder(f.yaw-old.yaw,tau));
                const double pitch=abs(f.tilt-old.tilt);
                assert(yaw<.116&&pitch<.075);
                highestYaw=max(highestYaw,yaw);
                highestSpeed[f.type]=max(highestSpeed[f.type],speed);
                velocity[i]=v;
                if(t>2.7&&t<4.5){
                    const auto rest=Exhibit::toScreen(p(still->shoal[i]));
                    const double closed=hypot(ar*(pointer.x-rest.x),pointer.y-rest.y)-
                                        hypot(ar*(pointer.x-visible.x),pointer.y-visible.y);
                    nearestApproach=max(nearestApproach,closed);
                    assert(f.panic==0);
                }
                if(t>5.2&&t<6.4&&f.panic>.13&&old.panic<=.13){
                    earliest=min(earliest,t);latest=max(latest,t);
                }
                if(t>5.2&&t<6.4)alarm[f.type]=max(alarm[f.type],f.panic);
            }
        }
        previous=*view;
    }
    assert(earliest>5.2+.035&&latest-earliest>.085);
    assert(nearestApproach>.045);
    if(plan.habitat==5){
        assert(alarm[11]>.45&&highestSpeed[11]>highestSpeed[7]*2);
    }else{
        assert(alarm[22]>.45&&highestSpeed[22]>highestSpeed[19]*1.9);
    }
    printf("%s at 864 columns: max %.2f degrees/frame and %.3f world units/s^2\n",
           habitat(plan.habitat).en,highestYaw*180/pi,highestAcceleration);
}

static void checkClockAndStock(){
    const auto plan=stoneMeadow();
    auto small=std::make_unique<Tank<432>>(),comparison=std::make_unique<Tank<432>>();
    auto large=std::make_unique<Tank<864>>();
    Exhibit scene,reference;
    Pointer pointer{};
    AquaCue cue{};
    double now=0;
    for(int i=0;i<=5.57*hz;i++){
        now=start+i*tick;
        pointerScript(i*tick,pointer,cue);
        scene.populate(*small,plan,now,cue,pointer);
        reference.populate(*comparison,plan,now,cue,pointer);
        same(*small,*comparison);
        auto repeat=pointer;repeat.moved=false;
        scene.populate(*small,plan,now+.29*tick,cue,repeat);
        School fractional=*small;
        scene.populate(*small,plan,now+.29*tick,cue,repeat);
        same(fractional,*small);
    }
    now+=.29*tick;
    // A painter rebuild can use the same motion state and another pixel grid.
    School before=*small;
    pointer.moved=false;
    scene.populate(*large,plan,now,cue,pointer);
    same(before,*large);
    Pointer paused;paused.set(.82,.23,4.);
    scene.populate(*large,plan,now,cue,paused);
    same(before,*large);
    scene.populate(*large,plan,now,cue,{});
    same(before,*large);

    auto changed=plan;
    assert(change(changed,0,6)&&change(changed,10,1)&&change(changed,11,-1));
    scene.populate(*large,changed,now,cue,{});
    for(int i=0;i<before.number;i++){
        const auto& f=before.shoal[i];
        if(f.type==11&&f.id%79==7)continue;
        assert(motion(f)==motion(find(*large,f.id)));
    }
    before=*large;
    scene.populate(*large,changed,now+tick,cue,{});
    for(int i=0;i<before.number;i++){
        const auto& f=before.shoal[i];
        assert((p(f)-p(find(*large,f.id))).length()<.012);
    }

    // Seeking or returning after a display sleep samples the quiet route.
    Exhibit fresh;
    for(double time:{924587.125,-19.21,31.171}){
        scene.populate(*large,plan,time,{},Pointer{});
        fresh.populate(*small,plan,time,{},Pointer{});
        same(*large,*small);
    }
    // A tap is itself timestamped and can be reconstructed on a new surface.
    AquaCue tap{};tap.trigger(Mode::Studio,false,60.132,.38,.28);
    scene.populate(*small,plan,60.10,{},{});
    for(int i=0;i<=60;i++)scene.populate(*small,plan,60.132+i*tick,tap,{});
    Exhibit recreated;
    recreated.populate(*large,plan,61.132,tap,{});
    same(*small,*large);
    assert(large->wakes.size()==1&&large->wakes[0].x==.38&&large->wakes[0].y==.28);
    puts("Repeated and fractional renders, pause, stock edits, density change, seeks, and tap replay agree.");
}

static void checkCrowdedShoal(){
    auto plan=emptyPlan(3);
    assert(change(plan,10,maxAnimals));
    Exhibit scene;
    auto tank=std::make_unique<Tank<432>>();
    School previous{};
    for(int frame=0;frame<=24*20;frame++){
        const double time=frame/24.;
        Pointer pointer;
        if(frame%96<57)pointer.set(.495+.483*sin(time*5.9),.501+.473*cos(time*7.6),4.4);
        scene.populate(*tank,plan,time,{},pointer);
        assert(tank->number==maxAnimals);
        for(int n=0;n<tank->number;n++){
            const auto& f=tank->shoal[n];
            const auto at=Exhibit::toScreen(p(f));
            assert(at.x>.034&&at.x<.996&&at.y>.068&&at.y<.936);
            assert(at.z>-.53&&at.z<.61);
            if(frame==0)continue;
            const auto advance=p(f)-p(previous.shoal[n]);
            assert(advance.length()<.027);
            if(advance.length()>.001)assert(advance.dot({f.ux,f.uy,f.uz})>0);
        }
        previous=*tank;
    }
    puts("A full 72-fish shoal turns inside the glass during repeated edge sweeps.");
}

int main(){
    checkSwimming(stoneMeadow());
    checkSwimming(recommended(7));
    checkClockAndStock();
    checkCrowdedShoal();
}
