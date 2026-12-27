#include "Aquarium/Exhibit.hpp"
#include <cassert>
#include <compression.h>
#include <cstdio>
#include <fstream>
#include <vector>

using namespace aquarium;

template<typename T> static std::unique_ptr<T> load(const std::string& file){
    std::ifstream in("build/Aquariums/"+file+".lzfse",std::ios::binary);
    assert(in.good());
    std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    auto route=std::make_unique<T>();
    assert(compression_decode_buffer(reinterpret_cast<uint8_t*>(route.get()),sizeof(T),
                                    bytes.data(),bytes.size(),nullptr,COMPRESSION_LZFSE)==sizeof(T));
    return route;
}

static double distance(const Fish& a,const Fish& b){
    return sqrt(sq(a.x-b.x)+sq(a.y-b.y)+sq(a.z-b.z));
}

static void samePose(const School& a,const School& b,int n){
    assert(n>0&&a.number>=n&&b.number>=n);
    for(int i=0;i<n;i++){
        const auto& f=a.shoal[i];const auto& g=b.shoal[i];
        assert(f.id==g.id&&f.type==g.type&&distance(f,g)<1e-8);
        assert(abs(f.yaw-g.yaw)<1e-8&&abs(f.beat-g.beat)<1e-7&&abs(f.roll-g.roll)<1e-8);
    }
}

static void verify(const Route* route,int habitat,int type,const ReefSpace* reef=nullptr){
    auto plan=recommended(habitat);
    const int size=plan.total();
    assert(plan.count[type]==size);
    auto a=std::make_unique<Tank<432>>();
    auto b=std::make_unique<Tank<864>>();
    Exhibit animation,mirror;
    double top=0,turn=0;
    int split=0,aligned=0;
    School last;
    // The two projections must recover identical positions and headings.
    // Look for a broad turn and regroup, while individual fish keep moving.
    for(int frame=0;frame<24*30;frame++){
        const double now=frame/24.;
        animation.populate(*a,plan,now,{}, {},route,reef);
        assert(a->number==size);
        double x=0,z=0;
        for(int i=0;i<size;i++){
            const auto& f=a->shoal[i];
            assert(f.type==type&&f.id==type*79+i);
            assert(abs(f.ux*f.ux+f.uy*f.uy+f.uz*f.uz-1)<1e-10);
            assert(abs(sin(f.tilt)-f.uy)<1e-9&&abs(cos(f.yaw)*cos(f.tilt)-f.ux)<1e-9);
            x+=f.ux;z+=f.uz;
            if(frame){
                const auto& prev=last.shoal[i];
                top=max(top,distance(f,prev));
                turn=max(turn,abs(remainder(f.yaw-prev.yaw,tau)));
            }
        }
        const double parallel=hypot(x,z)/size;
        if(parallel>.77)aligned++;
        if(parallel<.51)split++;
        if(frame%97==0){
            mirror.populate(*b,plan,now,{}, {},route,reef);
            samePose(*a,*b,size);
        }
        last=static_cast<const School&>(*a);
    }
    printf("habitat %d, %d swimmers: %d aligned frames, %d splitting frames, largest step %.4f and turn %.4f rad\n",
           habitat,size,aligned,split,top,turn);
    assert(top<.018 && turn<.24 && aligned>=8 && split>=8);
    constexpr double now=900037.25;
    animation.populate(*a,plan,now,{}, {},route,reef);
    auto add=plan;
    assert(change(add,type,1));
    animation.populate(*b,add,now,{}, {},route,reef);
    samePose(*a,*b,size);
    assert(b->number==size+1);
    animation.populate(*a,plan,now,{}, {},route,reef);
    samePose(*a,*b,size);
    // A tap is local to this view and rejoins the shared current.
    AquaCue tap;
    auto p=Exhibit::toScreen({a->shoal[0].x,a->shoal[0].y,a->shoal[0].z});
    tap.trigger(Mode::Studio,false,now,p.x,p.y);
    double response=0;
    for(int frame=0;frame<=24*12;frame++){
        double tick=now+frame/24.;
        animation.populate(*a,plan,tick,tap,{},route,reef);
        mirror.populate(*b,plan,tick,{}, {},route,reef);
        response=max(response,distance(a->shoal[0],b->shoal[0]));
    }
    assert(response>.01);
    samePose(*a,*b,size);
    // Adding fish must not replace a second species with a duplicate
    // track. The small reef fish keep their distinct local behaviours.
    if(blueWater(habitat)){
        auto both=emptyPlan(habitat);
        assert(change(both,50,10)&&change(both,51,9)&&change(both,20,1));
        animation.populate(*a,both,now,{}, {},route,reef);
        assert(a->number==20 && a->shoal[0].type==20 && a->shoal[1].type==50 && a->shoal[11].type==51);
        assert(distance(a->shoal[1],a->shoal[11])>.01);
    }
}

int main(){
    auto route=load<Route>("route-4");
    assert(route->valid(School::capacity));
    verify(route.get(),3,10);
    for(int h:{20,21}){
        auto course=load<ReefCourse>("course-"+std::to_string(h));
        assert(course->valid(h)&&!course->valid(3));
        verify(&course->path,h,h==20?50:51,&course->obstacles);
    }
    puts("Adaptive school ordering, camera projection, sparse sampling, stock, taps and regrouping passed.");
}
