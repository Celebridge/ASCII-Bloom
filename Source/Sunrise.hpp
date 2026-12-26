#pragma once
#include "Glyph.hpp"
#include "Mode.h"
#include "Solar.hpp"
#include "HarbourWaves.hpp"
#include <string>
#include <vector>

namespace harbour {
constexpr float exposureEV = .30f;
class Sunrise {
    // Pigment at a cell and the response of its brushstroke to wind and
    // short waves. No display-sized bitmaps or previous frames are kept.
    struct Cell {
        simd_float4 pigment;
        simd_float2 point;
        float ink, fog, strength, swell;
        unsigned char zone, direction;
    };
    std::string source;
    std::vector<Glyph> frame;
    std::vector<Cell> cells;
    std::vector<water::Sample> sea;
    int cols=0,rows=202;
    float pitch=1080.f/202,advance=.625f*pitch;
    float width=0, scale=1;
    bool project(float span);
    // The silhouette and the disc share the original sky cells.
    struct SolarCell {unsigned index; float x,y; simd_float3 haze;};
    std::vector<SolarCell> disc;
    void visitor(Morning morning);
public:
    void discard(){
        Sunrise fresh;
        fresh.source=source;fresh.setRows(rows);
        *this=std::move(fresh);
    }
    void setRows(int n){if(rows!=n){rows=n;pitch=1080.f/n;advance=.625f*pitch;width=0;}}
    int rowCount()const{return rows;}
    int columns() const {return cols;}
    void setSource(const std::string &path){source=path; width=0; frame.clear(); cells.clear(); disc.clear(); sea.clear();}
    const std::vector<Glyph>& draw(float span,double seconds,Morning morning={});
};
}
