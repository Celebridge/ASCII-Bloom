#pragma once
#include "Aquatic.hpp"
#include <memory>
#include <type_traits>

namespace aquarium {

// The moving foliage is baked separately from the six-byte Site grid. All
// coordinates are normalized to the drawing, so every density shares a bed.
struct Plants {
    static constexpr uint32_t format=1;
    static constexpr unsigned maxRoots=1024,maxStrokes=4608;
    enum Style : uint8_t { Stem, Leaf, Oval, Ruffled, Ribbon, Grass };
    struct Root {float x,y,reach,flex;};
    struct Stroke {
        float x,y,dx,dy,width,bend,curl,z;
        uint16_t root;
        uint8_t lo[3],hi[3],tone,style;
        uint8_t reserved[2];
        // A ribbon's widths and bends run across the screen; the other
        // strokes use widths and bends perpendicular to their chord.
    };
    uint32_t version,backdrop,rootCount,strokeCount;
    Root roots[maxRoots];
    Stroke strokes[maxStrokes];

    bool valid() const {
        if(version!=format||(backdrop!=2&&backdrop!=7&&backdrop!=11&&backdrop!=12&&backdrop!=13)||
           !rootCount||rootCount>maxRoots||!strokeCount||strokeCount>maxStrokes)return false;
        for(unsigned i=0;i<rootCount;i++){
            const auto& r=roots[i];
            if(!(abs(r.x)<2&&abs(r.y)<2&&r.reach>0&&r.reach<1&&r.flex>=0&&r.flex<=.3f))return false;
        }
        uint16_t lastRoot=0;
        for(unsigned i=0;i<strokeCount;i++){
            const auto& s=strokes[i];
            if(!(s.root>=lastRoot&&s.root<rootCount&&s.style<=Grass&&abs(s.x)<2&&abs(s.y)<2&&
                 abs(s.dx)<1&&abs(s.dy)<1&&(s.dx!=0||s.dy!=0)&&s.width>0&&s.width<.15f&&
                 abs(s.bend)<.2f&&abs(s.curl)<.2f&&abs(s.z)<1.27f))return false;
            if(s.style>=Ribbon&&s.dy>=0)return false;
            if(s.style==Stem&&s.curl<=0)return false;
            lastRoot=s.root;
        }
        return true;
    }
};

struct PlantFlow {
    double rootY,reach,scale,longWave,shortWave;

    PlantFlow(const Plants::Root& root,double time,unsigned index)
        :rootY(root.y),reach(root.reach),scale(reach*root.flex/ar),
         longWave(.79*time-5.7*root.x+2.1*root.y),
         shortWave(1.29*time-11.7*root.x+2.4*grainAt(index+430)){}

    // Both displacement and slope vanish at the foot. The advancing phase
    // reaches the free end later, while neighbouring shoots share a tide.
    double at(double y) const {
        const double u=clip((rootY-y)/reach,0.,1.16);
        return u*u*scale*(.76*sin(longWave-1.83*u)+.24*sin(shortWave-2.70*u));
    }
};

static_assert(std::is_trivially_copyable_v<Plants> && sizeof(Plants::Root)==16 && sizeof(Plants::Stroke)==44);
static_assert(sizeof(Plants)==16+16*Plants::maxRoots+44*Plants::maxStrokes);
}
