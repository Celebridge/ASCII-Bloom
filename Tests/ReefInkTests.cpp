#include "Aquarium/Tank.hpp"
#include <cassert>
#include <cstdio>

using namespace aquarium;
using Reef=Tank<432>;
constexpr int x=Reef::columns/2,y=Reef::H/2;
constexpr int cell=y*Reef::columns+x;
constexpr std::array<float,3> coral{.24f,.37f,.28f};
constexpr int branch=code('/');

struct Ink {
    std::array<float,3> color;
    int glyph;
};

template<bool reef=true>
static Ink crossing(Reef& tank,float front,float back,int samples,float obstacle=.24f){
    std::fill_n(tank.occupied,Reef::N,uint8_t(0));
    tank.occupied[cell]=1;
    tank.layout=20;
    tank.waterDepth[cell]=obstacle;
    std::copy(coral.begin(),coral.end(),tank.rgb+3*cell);
    tank.symbol[cell]=branch;
    const int first=x*MX+y*MY*Reef::wx;
    for(int n=0;n<MX*MY;n++){
        const int at=first+(n/MX)*Reef::wx+n%MX;
        tank.zz[at]=n<samples?front:back;
        tank.lum[at]=.76f;
        tank.mat[at]=Reef::scadSilver;
        tank.glimmer[at]=Reef::plainInk;
    }
    tank.studioFishInk<reef>();
    return {{tank.rgb[3*cell],tank.rgb[3*cell+1],tank.rgb[3*cell+2]},tank.symbol[cell]};
}

static void checkSchoolCrossing(Reef& tank,int habitat,int type){
    auto render=[&](double depth){
        tank.customStock=true;
        tank.layout=habitat;
        tank.number=1;
        tank.time=2.;
        auto& f=tank.shoal[0];
        f={};
        f.type=type;
        f.L=.14;
        f.beat=.67;
        f.roll=.02;
        tank.place(f,.53,.49,depth,0.,.034);
        for(int k=0;k<Reef::N;k++){
            const bool twig=abs(k%Reef::columns-x)<2;
            tank.waterDepth[k]=twig?.22f:-1.27f;
            tank.symbol[k]=twig?branch:code('.');
            std::copy(coral.begin(),coral.end(),tank.rgb+3*k);
        }
        tank.schools();
    };
    render(-.25);
    int hidden=0;
    for(int k=0;k<Reef::N;k++)if(abs(k%Reef::columns-x)<2 && tank.occupied[k]){
        assert(tank.symbol[k]==branch);
        assert(std::equal(coral.begin(),coral.end(),tank.rgb+3*k));
        hidden++;
    }
    assert(hidden>5);
    render(.40);
    int visible=0;
    for(int k=0;k<Reef::N;k++)if(abs(k%Reef::columns-x)<2 && tank.occupied[k] && tank.symbol[k]!=branch)visible++;
    assert(visible>5);
}

int main(){
    auto tank=std::make_unique<Reef>();
    const auto behind=crossing(*tank,.24f,.12f,MX*MY);
    assert(behind.color==coral && behind.glyph==branch);

    // A fraction of the fish crossing toward the glass mixes into the
    // corresponding fraction of the cell. The branch keeps its ink.
    const auto edge=crossing(*tank,.241f,.22f,1);
    const auto half=crossing(*tank,.241f,.22f,3);
    const auto near=crossing(*tank,.241f,.22f,MX*MY);
    assert(edge.glyph==branch && half.glyph==branch && near.glyph!=branch);
    for(int c=0;c<3;c++){
        assert(abs(edge.color[c]-mix(coral[c],near.color[c],1./6))<2e-6);
        assert(abs(half.color[c]-mix(coral[c],near.color[c],.5))<2e-6);
    }

    // The stroke crosses the same fish at three different world depths.
    const auto nearBranch=crossing(*tank,.16f,-.20f,MX*MY,.24f);
    const auto midBranch=crossing(*tank,.16f,-.20f,MX*MY,.03f);
    const auto farBranch=crossing(*tank,.16f,-.20f,MX*MY,-.16f);
    assert(nearBranch.color==coral && nearBranch.glyph==branch);
    assert(midBranch.color==farBranch.color && midBranch.glyph==farBranch.glyph);
    assert(midBranch.color!=coral && midBranch.glyph!=branch);

    // A water cell keeps the established fish compositor.
    const auto water=crossing(*tank,.24f,-6.f,2,-1.27f);
    const auto original=crossing<false>(*tank,.24f,-6.f,2,-1.27f);
    assert(water.color==original.color && water.glyph==original.glyph);
    // The custom Haoliang background is deeper than the cleared z
    // samples. Empty corners must not inherit pigment from an earlier fish.
    auto deep=crossing<false>(*tank,.24f,-6.f,2,-10.f);
    assert(deep.color==original.color && deep.glyph==original.glyph);
    checkSchoolCrossing(*tank,7,22);
    checkSchoolCrossing(*tank,8,20);
    checkSchoolCrossing(*tank,20,50);
    checkSchoolCrossing(*tank,21,51);
    puts("Near, middle and far branches retain correct six-sample fish coverage.");
}
