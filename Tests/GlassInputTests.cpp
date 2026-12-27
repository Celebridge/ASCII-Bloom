#include "Aquarium/GlassInput.hpp"
#include "AquaOptions.hpp"
#include <cassert>
#include <cstdio>
using namespace aquarium;
int main(){
    GlassInput glass;
    constexpr double aspect=16./9.;
    assert(!glass.sample(.0,aspect));
    glass.observe(.51,.25);
    assert(glass.sample(.01,aspect) && glass.speed==0.);
    for(int i=1;i<=60;i++){
        for(int n=0;n<6;n++)glass.observe(.51+(.005*i+.001*n),.25);
        assert(glass.sample(.01+i/24.,aspect));
        assert(glass.speed<.4);
    }
    glass.observe(.26,.26);
    assert(glass.sample(.01+61./24,aspect) && glass.speed>1.08);
    for(int i=62;i<90;i++)assert(!glass.sample(.01+i/24.,aspect));
    assert(glass.speed<.0001);
    glass.clear();
    glass.observe(.95,.30);
    assert(glass.sample(8.,aspect) && glass.speed==0.);
    glass.observe(.02,.75);
    assert(glass.sample(20.,aspect) && glass.speed==0.);
    glass.observe(.028,.75);
    assert(!glass.sample(20.002,aspect));
    assert(glass.sample(20.04,aspect) && glass.speed<.5);
    glass.observe(NAN,.5);assert(!glass.inside);
    AquaCue cue;cue.trigger(Mode::Studio,false,1.25,.77,.11);
    assert(cue.x==.77&&cue.y==.11);
    cue.trigger(Mode::Studio,false,1.5);assert(cue.x==.5&&cue.y==.44);
    puts("Canvas input: burst coalescing, idle, swipe, re-entry, clock gaps and tap placement verified");
}
