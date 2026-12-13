#include "Scene.hpp"
#include "Playback.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>

using Frame=std::vector<Glyph>;
static bool same(const Frame &a,const Frame &b){
    return a.size()==b.size() && !memcmp(a.data(),b.data(),a.size()*sizeof(Glyph));
}
int main(){
    Starry sky;
    assert(sky.draw(1920,0).empty());
    sky.setSource("Assets/Starry/StarryNight.jpg");
    Frame ref=sky.draw(1920,waveKeySecond);
    assert(ref.size()>100000);
    Frame prev=sky.draw(1920,0.);
    assert(same(prev,sky.draw(1920,wavePeriod)));
    assert(same(ref,sky.draw(1920,2*wavePeriod+waveKeySecond)));
    Frame negative=sky.draw(1920,-1.);
    assert(same(negative,sky.draw(1920,wavePeriod-1.)));
    std::set<unsigned> tips,windows;
    constexpr int frames=388;
    int referenceCount=0,minChanges=int(ref.size()),maxChanges=0,seam=0;
    // Project changes in the rendered green channel onto each local
    // tangent. A positive score denotes clockwise motion in screen space.
    auto ground=[](const Glyph& g){return float((int(g.ink.a)>>8)&255);};
    double spin[2]={},energy[2]={};
    // Sample the tail of the vortex and the wind over the eastern ridge
    // on both sides of each former edge, and directly on the join.
    struct Band { double forward=0, energy=0; int changes=0,total=0; };
    Band bands[2][3]{};
    const int stride=int(ref.size()/202);
    for(int n=1;n<=frames;++n){
        double t=n<=240?n/24.:10+(wavePeriod-10)*(n-240)/148.;
        const auto &next=sky.draw(1920,t);
        assert(next.size()==ref.size());
        if(same(ref,next)) {assert(n==240);++referenceCount;}
        int differences=0;
        for(unsigned k=0;k<next.size();k++){
            auto &a=prev[k];auto &b=next[k];
            assert(!memcmp(&a.position,&b.position,3*sizeof(float)));
            assert(b.position.w>=1 && b.position.w<=94);
            float x=481+(a.position.x-960)*721/1080;
            float y=381.5f+(a.position.y-540)*721/1080;
            auto slope=[&](int offset){
                return ground(next[k+offset])-ground(next[k-offset])+
                       ground(prev[k+offset])-ground(prev[k-offset]);
            };
            int side=x>481;
            float dxEdge=x-(side?930:32),tilt=side?-.45f:.83f;
            if(fabsf(dxEdge)<60 && fabsf(y-(side?329:192)-tilt*dxEdge)<43){
                auto &band=bands[side][int((dxEdge+60)/40)];
                double direction=(ground(a)-ground(b))*(slope(1)/.625f+tilt*slope(stride));
                band.total++;
                band.changes+=a.position.w!=b.position.w;
                band.forward+=direction;
                band.energy+=fabs(direction);
            }
            if(!memcmp(&a,&b,sizeof(Glyph)))continue;
            assert(a.position.w!=b.position.w);
            // A moon core, a trunk and the steeple stay put.
            assert(!(x>830 && x<877 && y>118 && y<161));
            assert(!(x>190 && x<214 && y>350 && y<685));
            assert(!(x>536 && x<549 && y>484 && y<597));
            if(x>176 && x<220 && y>50 && y<138)tips.insert(k);
            int j=x>598?1:0;
            float dx=x-(j?657:494),dy=y-(j?362:253),radius=hypotf(dx,dy);
            if(radius>(j?33:36) && radius<(j?68:110)){
                float angular=(ground(b)-ground(a))*(dy*slope(1)/.625f-dx*slope(stride))/radius;
                spin[j]+=angular;
                energy[j]+=fabsf(angular);
            }
            if(y>580){
                assert(x>455 && x<792 && y>607 && y<710);
                windows.insert(k);
            }
            ++differences;
        }
        minChanges=std::min(minChanges,differences);
        if(n<frames)maxChanges=std::max(maxChanges,differences);
        else seam=differences;
        prev=next;
    }
    assert(minChanges>0 && seam<maxChanges*1.08);
    assert(referenceCount==1 && tips.size()>10 && windows.size()>40 && windows.size()<180);
    assert(spin[0]>.2*energy[0] && spin[1]<-.12*energy[1]);
    for(auto &side:bands){
        for(auto b:side){
            assert(b.forward>.25*b.energy && b.changes>.16*b.total);
            printf(" %.1f%%",100.*b.changes/b.total);
        }
        puts(" of cells changed per frame across the join");
    }
    assert(!sky.draw(2520,4).empty());
    assert(!sky.draw(607.5,4).empty());
    assert(same(ref,sky.draw(1920,10)));
    Scene modes;
    modes.setStarrySource("Assets/Starry/StarryNight.jpg");
    modes.setWaveSource("Assets/Kanagawa/DP130155.jpg");
    assert(same(ref,modes.draw(1920,10,Mode::Starry)));
    for(auto m:{Mode::BlackHole,Mode::Kanagawa,Mode::Rain,Mode::Butterfly})
        assert(!modes.draw(1920,3,m).empty());
    assert(same(ref,modes.draw(1920,10,Mode::Starry)));
    printf("Starry | %zu fixed cells, 388 frames, one reference | changes %d..%d, seam %d | %zu upper-tip cells, %zu lit window cells, both curls active\n",ref.size(),minChanges,maxChanges,seam,tips.size(),windows.size());
}
