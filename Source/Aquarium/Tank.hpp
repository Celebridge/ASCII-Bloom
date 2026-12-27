#pragma once
#include "Aquatic.hpp"
#include "ReefSpace.hpp"
#include "CellPacking.hpp"
#include "RiverLight.hpp"
#include "SunWindow.hpp"
#include "Library.hpp"
#include "Plants.hpp"
#include <array>
#include <memory>
namespace aquarium {
constexpr int old=0,creek=1,garden=2,cove=3,haoliang=4;
struct Site{uint8_t r,g,b,glyph;int8_t depth;uint8_t tag;};
struct Region{const Site *sites;};
struct Reed {float bx,by,dx,h,width,z,wind,shade,twist,curve,flex;};
struct Mote {float x,y,z,phase,g;};
struct Bubble {float x,y,t,s,ph;};
struct RiverCell {uint16_t bed;int16_t depth;uint16_t streak;uint8_t mark,shade;int8_t rough,grain2;};
struct Bank {Reed grass[200];Mote dust[460];Bubble bubbles[35];};
static_assert(sizeof(RiverCell)==10 && sizeof(Bank)==(200*11+460*5+35*5)*4);
template<int W> struct River {Bank bank;RiverCell cells[W*rowsFor(W)];};
struct Fish {
    int id,type,group;
    double x,y,z,L,yaw,tilt,roll,turn,beat,ux,uy,uz,lane,tempo,bias,v,mass,panic,fx,fy,fz,energy;
    double spread=0,nibble=0;
};
struct Wave{double x,y,strength,born;};
struct Pulses {
    int count=0;Wave list[9];
    int size()const{return count;}
    Wave& operator[](int i){return list[i];}
    Wave *begin(){return list;}Wave *end(){return list+count;}
    void clear(){count=0;}
    void pop_front(){if(!count)return;count--;for(int i=0;i<count;i++)list[i]=list[i+1];}
    void add(Wave q){if(count==9)pop_front();list[count++]=q;}
};
struct School{
    static constexpr int capacity=72;
    Fish shoal[capacity];
    const ReefSpace* reef=nullptr;
    int number=0,habitatID=0;
    uint32_t seed=60127;
    double random(){seed=1664525u*seed+1013904223u;return double(seed)/4294967296.;}
    double extraFlow=0,time=0,shy=0,retreat=0,showTime=-100;
    double surge(){ const double d=time-showTime;return habitatID==creek?fade(0,1.32,d)*fade(8.4,6.25,d):0.; }
    bool detail=false;
    struct {double x=0,y=0,age=100,force=0;bool active=false;}pnt;
    Pulses wakes;
    void tap(double x=.5,double y=.44,double strength=1.5){
        shy=1;wakes.add({x,y,strength,time});pnt.force=0;
    }
    void point(double x,double y,double speed){
        pnt.x=x;pnt.y=y;pnt.age=0;pnt.active=true;
        if(speed>1.08&&(!wakes.size()||time-wakes[wakes.size()-1].born>.082))tap(x,y,min(1.2,.45+speed*.24));
    }
    void leave(){pnt.active=false;}
    #include "Shoal.inc"
    #include "Swimming.inc"
};
template<int W> inline void prepareWaves(double (&sine)[3][W],double (&cosine)[3][W]){
    for(int i=0;i<W;i++)for(int j=0;j<3;j++){
        const double phase=(i+.5)/W*(j==0?16.8:j==1?33.:67.);
        sine[j][i]=sin(phase);cosine[j][i]=cos(phase);
    }
}
template<int W> struct PortraitBed {
    double time=0,extraFlow=0;
    int habitatID=garden;
    bool detail=false;
    Pulses wakes{};
    SunWindow lightBox;
    double waveSine[3][W],waveCosine[3][W];
    #include "Bed.inc"
    #include "Scene.inc"
    PortraitBed(){seedBed();prepareWaves<W>(waveSine,waveCosine);}
};
template<int W> struct Tank:School {
    #include "Bed.inc"
    static constexpr int wx=W*MX, hy=H*MY, sub=wx*hy;
    bool customStock=false;
    SunWindow lightBox;
    #include "Shapes.inc"
    Tank(){
        seedBed();
        prepareWaves<W>(waveSine,waveCosine);
    }
    uint8_t occupied[N];
    double waveSine[3][W],waveCosine[3][W];
    float zz[sub],lum[sub];uint8_t mat[sub],glimmer[sub],spectral=0;
    float vx[1400],vy[1400],vz[1400],vl[1400];
    float spineX[33],spineY[33],spineZ[33],sideX[33],sideY[33],sideZ[33];
    double upX,upY,upZ,fishL,slim;
    int vertexCount=0;
    #include "Fish.inc"
    #include "Penguin.inc"
    #include "Varieties.inc"
    #include "Shrimps.inc"
    #include "Scene.inc"
    #include "Haoliang.inc"
    const uint8_t* render(const Site* sites){
        print({sites});
        if(!detail)schools();
        inverts();
        return packRGB();
    }
};
}
