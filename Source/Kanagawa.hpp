#pragma once
#include "Mode.h"
#include <simd/simd.h>
#include <vector>
#include <cstdint>
#include <string>

struct Glyph;

// All art coordinates are in a 600-wide reproduction of Met JP1847. Only the
// printable character grid reaches the GPU. No scan is bound as a texture.
class Kanagawa {
    struct Cell {
        float x,y,boat,weight,phase,rate,breaker,lip;
        uint8_t base; bool splash;
        int hull;
        uint32_t seed;
    };
    std::vector<simd_float4> plate;
    std::vector<Cell> grid;
    std::vector<float> spray;
    // Lazy tone cache. Only animated cells consume a byte per exposure.
    std::vector<unsigned> moving;
    std::vector<std::vector<uint8_t>> cache;
    std::string source;
    float width=0, pitch=0, origin=0, top=0;
    int level=1;
    int nx=0,ny=0,percent=defaultWavePercent;
    bool load();
    simd_float4 sample(float x,float y) const;
    int material(const Cell& cell,float x,float y) const;
    void project(float span,std::vector<Glyph>& frame);
    void drawPhase(float span,double relativePhase,std::vector<Glyph>& frame, int key=-1);
public:
    struct Layout { unsigned cols,rows,x,y,w,h; float pitch; };
    Layout layout{};
    void trim(){ for(auto &entry:cache)std::vector<uint8_t>().swap(entry); }
    void discard(){
        Kanagawa fresh;
        fresh.source=source;fresh.level=level;fresh.percent=percent;
        *this=std::move(fresh);
    }
    void setLevel(int value){if(level!=value){level=value;width=0;cache.clear();}}
    void setPercent(int value);
    void setSource(std::string path) { source=path; plate.clear(); cache.clear(); width=0; }
    bool ready() const { return !plate.empty(); }
    void draw(float span,double seconds,std::vector<Glyph>& frame);
    void reference(float span,std::vector<Glyph>& frame) { drawPhase(span,0.,frame); }
};
