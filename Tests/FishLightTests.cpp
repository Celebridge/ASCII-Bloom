#include "Aquarium/Playback.hpp"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

using namespace aquarium;
using Scene=Tank<576>;
struct Sample {double value=0,green=0,blue=0;int count=0;std::vector<uint8_t> cells;};

// Isolate the body from changes in layout and exposure. Keep pose, camera
// and swim cycle frozen, then change only the strength of the top light.
static Sample pose(Scene &tank,RiverLight &lamp,int type,double yaw,float strength){
    tank.customStock=true;tank.layout=species(type).marine?7:5;
    tank.optics=&lamp;tank.time=3.25;tank.number=1;
    for(auto& row:lamp.shafts.values)std::fill_n(row,lamp.cols,strength);
    for(int i=0;i<Scene::N;i++){
        tank.rgb[3*i]=.02;tank.rgb[3*i+1]=.05;tank.rgb[3*i+2]=.08;
        tank.waterDepth[i]=-2;tank.symbol[i]=0;
    }
    auto& f=tank.shoal[0];
    f={};f.id=f.type=type;f.L=.161;f.beat=.54;f.spread=.46;f.bias=.31;f.roll=-.06;
    tank.place(f,.50,.42,.25,yaw,.046);
    tank.schools();
    auto pixels=tank.packRGB();
    Sample s;
    for(int i=0;i<Scene::N;i++)if(tank.occupied[i]){
        assert(pixels[i*4]<95);
        s.cells.insert(s.cells.end(),pixels+i*4,pixels+4*i+4);
        s.value+=.25*pixels[4*i+1]+.55*pixels[4*i+2]+.2*pixels[4*i+3];
        s.green+=pixels[4*i+2];s.blue+=pixels[4*i+3];s.count++;
    }
    assert(s.count>30);
    s.value/=s.count;
    return s;
}

int main(){
    auto tank=std::make_unique<Scene>();
    auto lamp=std::make_unique<RiverLight>();
    for(int type:{0,10,11,20,22,29,50,51}){
        auto dim=pose(*tank,*lamp,type,0,.012f);
        auto lit=pose(*tank,*lamp,type,0,1.6f);
        auto turned=pose(*tank,*lamp,type,1.10,1.6f);
        auto again=pose(*tank,*lamp,type,0,1.6f);
        assert(lit.cells==again.cells && dim.count==lit.count);
        const double colourShift=abs(lit.green/lit.blue-turned.green/turned.blue);
        printf("type %d dark %.2f lit %.2f chroma change %.3f\n",type,dim.value,lit.value,colourShift);
        assert(lit.value>dim.value+1. && turned.count<lit.count);
        if(type==22||type==29)assert(colourShift>.025);
    }
}
