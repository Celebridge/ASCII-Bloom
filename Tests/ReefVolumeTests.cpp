#include "Aquarium/Tank.hpp"
#include "Aquarium/ReefSpace.hpp"
#include "../Scripts/BakeReef.hpp"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

using namespace aquarium;

namespace {
constexpr int width=1152,height=rowsFor(width);

void rectangle(std::vector<Site>& sites,double x0,double x1,double y0,double y1,int8_t front,uint8_t tag){
    for(int y=int(y0*height);y<int(y1*height);y++)
        for(int x=int(x0*width);x<int(x1*width);x++)
            sites[y*width+x]={0,0,0,0,front,tag};
}

double u(int x){return (x+.5)/ReefSpace::nx;}
double v(int y){return (y+.5)/ReefSpace::ny;}

void checkExactDistance(const ReefSpace& space,int ix,int iy,int iz){
    const int value=space.distance[ReefSpace::index(ix,iy,iz)];
    int nearest=3*ReefSpace::nx*ReefSpace::nx;
    for(int z=0;z<ReefSpace::nz;z++)for(int y=0;y<ReefSpace::ny;y++)for(int x=0;x<ReefSpace::nx;x++){
        const int other=space.distance[ReefSpace::index(x,y,z)];
        if((other<0)==(value<0))continue;
        const int dx=x-ix,dy=y-iy,dz=z-iz;
        nearest=std::min(nearest,dx*dx+dy*dy+dz*dz);
    }
    assert(std::abs(value)==std::min(127,int(std::lround(4*(std::sqrt(nearest)-.5)))));
}
}

int main(){
    auto volume=std::make_unique<ReefSpace>();
    std::vector<Site> sites(width*height,Site{0,0,0,0,26,0});
    assert(!bakeReefSpace(*volume,nullptr,width,height,21));
    assert(!bakeReefSpace(*volume,sites.data(),width,0,21));
    assert(!bakeReefSpace(*volume,sites.data(),width,height,7));
    assert(bakeReefSpace(*volume,sites.data(),width,height,20));
    for(auto d:volume->distance)assert(d==127);

    // The arch has a visible opening between the feet and across its
    // entire depth. A disconnected rock and coral share one coarse XY bin.
    rectangle(sites,.35,.41,.31,.75,18,1);
    rectangle(sites,.59,.65,.31,.75,18,1);
    rectangle(sites,.35,.65,.28,.37,18,1);
    rectangle(sites,.10,.89,.83,.94,-3,3);
    constexpr int forkX=88,forkY=15,stackX=100,stackY=39;
    sites[int(v(forkY)*height)*width+int(u(forkX)*width)]={0,0,0,0,41,2};
    const int stack=int(v(stackY)*height)*width+int(u(stackX)*width);
    sites[stack]={0,0,0,0,36,1};
    sites[stack+1]={0,0,0,0,2,4};
    assert(bakeReefSpace(*volume,sites.data(),width,height,21));

    const auto sample=[&](double x,double y,double z){return volume->read(x,y,z);};
    for(double z:{-.24,-.02,.08,.19,.40})assert(sample(.50,.53,z).gap>.08);
    assert(sample(.38,.52,.08).gap<-.025 && sample(.50,.32,.08).gap<-.025);
    assert(sample(.62,.52,.08).gap<-.025);
    const auto front=sample(.38,.52,.226),back=sample(.38,.52,-.08);
    assert(front.gap>.03 && front.gap<.055 && front.dz>.9);
    assert(back.gap>.045 && back.dz<-.9);
    auto edge=sample(.421,.52,.08);
    assert(edge.gap>0 && edge.du>.9 && std::abs(edge.dv)<.1 && std::abs(edge.dz)<.1);
    const auto ceiling=sample(.50,.386,.08);
    assert(ceiling.gap>0 && ceiling.dv>.9 && std::abs(ceiling.du)<.1 && std::abs(ceiling.dz)<.1);
    assert(sample(u(forkX),v(forkY),.397).gap<0);
    assert(sample(u(forkX+1),v(forkY),.397).gap>0);
    assert(sample(u(forkX),v(forkY),.352).gap>.018);
    assert(sample(u(stackX),v(stackY),.30).gap<0);
    assert(sample(u(stackX),v(stackY),.10).gap>.035);
    assert(sample(u(stackX),v(stackY),.00).gap<0);
    assert(sample(.49,.87,-.040).gap<0);
    assert(sample(.49,.87,-.09).gap>.025 && sample(.49,.87,.02).gap>.025);

    checkExactDistance(*volume,49,37,60);
    checkExactDistance(*volume,49,37,68);
    checkExactDistance(*volume,90,17,82);
    checkExactDistance(*volume,78,19,61);
    checkExactDistance(*volume,14,68,50);

    assert(volume->sway==0.);
    assert(bakeReefSpace(*volume,sites.data(),width,height,8));
    assert(volume->sway==1./ReefSpace::scale);
    assert(sample(.50,.53,.08).gap>.08 && sample(.38,.52,.08).gap<0);
    puts("Reef distance fields: planar normals, a through-arch, isolated branches, a depth gap and thin sand");
}
