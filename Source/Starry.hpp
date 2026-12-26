#pragma once
#include "Glyph.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Positions are immutable between resizes. Only a glyph and its two inks
// change. Each moving sky cell stores a short strip of upstream light samples.
class Starry {
    static constexpr int reach=20;
    struct Thread {
        unsigned index;
        uint8_t ramp, direction, rate;
        float weight, accent, phase;
        std::array<uint8_t,2*reach+1> path;
    };
    struct Detail {
        unsigned index;
        float x,y,strength,phase;
        int group;
    };
    std::string source;
    std::vector<simd_uchar4> scan;
    std::vector<Glyph> frame;
    std::vector<Thread> threads;
    std::vector<Detail> tips, lamps;
    int rows=202;
    float width=0;
    bool load();
    simd_float3 paint(float x,float y) const;
    void project(float span);
    void expose(float phase);
public:
    void discard(){
        Starry fresh;
        fresh.source=source;fresh.rows=rows;
        *this=std::move(fresh);
    }
    void setRows(int n){if(rows!=n){rows=n;width=0;}}
    int rowCount()const{return rows;}
    void setSource(const std::string& path) { source=path; width=0; scan.clear(); frame.clear(); }
    const std::vector<Glyph>& draw(float span,double seconds);
};
