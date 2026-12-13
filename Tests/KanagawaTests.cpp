#include "Scene.hpp"
#include "Playback.hpp"
#include <cassert>
#include <cstdio>
#include <ctime>
#include <array>
#include <cstring>

using Grid=std::vector<Glyph>;
static bool identical(const Grid& a,const Grid& b) {
    return a.size()==b.size() && !memcmp(a.data(),b.data(),a.size()*sizeof(Glyph));
}
static void exercise(float width,int strength) {
    Kanagawa scene;
    scene.setSource("Assets/Kanagawa/DP130155.jpg");
    scene.setPercent(strength);
    Grid proof,frame,first;
    scene.reference(width,proof);
    assert(!proof.empty());
    scene.draw(width,waveKeySecond,frame);
    assert(identical(frame,proof));
    scene.draw(width,waveKeySecond+wavePeriod*2,frame);
    assert(identical(frame,proof));
    scene.draw(width,0,first);
    scene.draw(width,wavePeriod,frame);
    assert(identical(frame,first) && !identical(frame,proof));
    const float scale=std::min(width/600,1080.f/403);
    double now=clock();int anchorCells=0;
    int seen=0, changed=0, maxChange=0, ticks=388;
    size_t mainChanges=0,baseChanges=0;
    std::array<simd_float4,95> color{}; bool known[95]={};
    int minChange=int(first.size());
    Grid previous=first;
    for(int f=1;f<=ticks;f++){
        double t=f<=240?10.*f/240.:10+(wavePeriod-10)*(f-240)/148;
        scene.draw(width,t,frame);
        assert(frame.size()==first.size());
        if(identical(frame,proof)) {++seen;assert(f==240);}
        int delta=0;
        for(size_t i=0;i<frame.size();i++){
            auto &cell=frame[i];
            auto p=cell.position;
            assert(!memcmp(&first[i].position,&p,sizeof(float)*3));
            assert(p.w>=0 && p.w<=94 && p.w==floorf(p.w));
            assert(cell.ink.w>=0 && cell.ink.w<=15);
            assert(std::isfinite(cell.ink.x+cell.ink.y+cell.ink.z));
            float x=300+(p.x-width/2)/scale,y=201.5f+(p.y-540)/scale;
            if((x>9 && x<56 && y>24 && y<127) || (x>364 && x<403 && y>255 && y<278)){
                if(f==1)anchorCells++;
                assert(!memcmp(&cell,&first[i],sizeof(cell)));
            }
            if(known[int(p.w)])assert(!memcmp(&color[int(p.w)],&cell.ink,sizeof(cell.ink)));
            else {color[int(p.w)]=cell.ink;known[int(p.w)]=true;}
            bool differs=memcmp(&cell,&previous[i],sizeof(cell))!=0;
            if(x>=120 && x<245 && y>=35 && y<184){
                if(differs)mainChanges++;
                // Interior ink may flow, but outer foam and air must not move.
                int background=int(proof[i].ink.w);
                if(!strength && (background==0 || background==4 || background>=12))
                    assert(!memcmp(&cell,&proof[i],sizeof(cell)));
            }
            if(x>240 && x<590 && y>318 && y<400 && differs)baseChanges++;
            delta+=differs;
        }
        if(f==ticks) assert(delta<=maxChange+100);
        maxChange=std::max(maxChange,delta);minChange=std::min(minChange,delta);changed+=delta;
        previous=frame;
    }
    assert(mainChanges>0 && baseChanges>0);
    assert(anchorCells>800 && seen==1 && minChange>0);
    printf("Swell %d%%, %zu interior and %zu lower-water changes per pass\n",strength,mainChanges,baseChanges);
    scene.setPercent(strength==25?0:25);
    scene.draw(width,0,frame);
    assert(!identical(frame,first));
    scene.setPercent(strength);
    scene.draw(width,0,frame);
    assert(identical(frame,first));
    scene.draw(width,10.,frame);
    assert(identical(frame,proof));
    printf("span %.2f | %zu fixed glyphs | %d title / Fuji cells fixed | %.1f changes/frame (%d..%d) | one reference | %.2f ms/frame incl checks\n",width,frame.size(),anchorCells,double(changed)/ticks,minChange,maxChange,1000.*(clock()-now)/CLOCKS_PER_SEC/ticks);
}
int main(){
    assert(std::abs(waveKeySecond/wavePeriod-goldenFraction) < 1e-15);
    for(double speed:{.5,1.,1.5}){
        Playback transport; transport.rate(0,speed);
        assert(transport.frame(10./speed,wavePeriod).seconds==10.f);
        assert(transport.frame((wavePeriod+10.)/speed,wavePeriod).seconds==10.f);
    }
    exercise(1920,25);exercise(1080.f*600/403,0);exercise(1080.f*600/403,100);
    Scene scenes;scenes.setWaveSource("Assets/Kanagawa/DP130155.jpg");
    auto a=scenes.draw(1920,10,Mode::Kanagawa);
    for(auto kind:{Mode::Butterfly,Mode::Rain,Mode::BlackHole}) assert(!scenes.draw(1920,2,kind).empty());
    assert(identical(a,scenes.draw(1920,10,Mode::Kanagawa)));
    assert(!scenes.draw(607.5f,1,Mode::Kanagawa).empty());
    assert(identical(a,scenes.draw(1920,10,Mode::Kanagawa)));
    printf("Golden ratio %.12f, loop %.9f s, transport and resize OK\n",waveKeySecond/wavePeriod,wavePeriod);
}
