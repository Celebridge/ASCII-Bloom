#include "Scene.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>

static void check(float width) {
    Scene scene;
    const auto first=scene.draw(width,0,Mode::BlackHole);
    auto prev=first;
    assert(!first.empty());
    constexpr int fps=24, count=orbitSeconds*fps;
    unsigned drift=0, sizeChanges=0, low=unsigned(first.size()), high=0, total=0;
    std::array<float,95> greys;
    greys.fill(-1);
    std::set<std::pair<float,float>> places;
    for(auto &g:first) {
        bool inserted=places.insert({g.position.x,g.position.y}).second;
        assert(inserted && g.position.z==first[0].position.z);
    }
    for(int f=1; f<=count; f++) {
        const auto &now=scene.draw(width,f/float(fps),Mode::BlackHole);
        assert(now.size()==first.size());
        unsigned changed=0;
        for(size_t i=0;i<now.size();i++) {
            auto p=now[i].position,q=first[i].position,ink=now[i].ink;
            drift+=(p.x!=q.x || p.y!=q.y);
            sizeChanges+=p.z!=q.z;
            assert(p.w>=0 && p.w<=94 && p.w==floorf(p.w));
            assert(ink.x==ink.y && ink.x==ink.z && ink.w==0);
            float &grey=greys[int(p.w)];
            if(grey<0) grey=ink.x;
            assert(ink.x==grey);
            changed+=p.w!=prev[i].position.w;
        }
        low=std::min(low,changed); high=std::max(high,changed);
        total+=changed;
        prev=now;
    }
    assert(!drift && !sizeChanges && low>0);
    assert(!memcmp(prev.data(),first.data(),first.size()*sizeof(Glyph)));
    scene.density(Mode::BlackHole,1);
    assert(scene.draw(width,0,Mode::BlackHole).size()!=first.size());
    scene.density(Mode::BlackHole,2);
    const auto &back=scene.draw(width,0,Mode::BlackHole);
    assert(back.size()==first.size() && !memcmp(back.data(),first.data(),first.size()*sizeof(Glyph)));
    printf("%.0f x 1080 | %zu fixed cells | %d intervals, drift %u, resized %u | glyph changes/interval min %u mean %.0f max %u | mono, per-char grey, loop, mode switching OK\n",
        width,first.size(),count,drift,sizeChanges,low,float(total)/count,high);
}
int main() { check(1920.f); check(1080.f); check(607.5f); }
