#pragma once

#include "Mode.h"
#include <array>
#include <cstdint>
#include <vector>

struct Glyph;

// Screen-space samples are calculated once. During playback, neither the
// observer nor a single text cell changes position, orientation or size.
class Orbit {
    struct Hit {
        float logRadius, angle, weight, shear;
    };
    struct Cell {
        Hit hits[3];
        float noise, rim, phase, star, margin, radius;
        int count;
        uint32_t seed;
    };
    std::vector<Cell> cells;
    // One byte (a tone index) per drawn cell. No frames or textures are saved to disk.
    std::array<std::vector<uint8_t>,orbitTicks> frames;
    float canvas = 0;
    int density=720;
    bool wide=true;
    float dx=0,dy=0,fontSize=0;
    std::vector<int> slots;
    int cols=0,rows=0;
    void visit(std::vector<Glyph>& grid,lens::Visit flight)const;
    uint8_t evaluate(const Cell& cell,float angle) const;
    void trace(float width, std::vector<Glyph>& grid);
public:
    float shadow(float width)const{
        return wide?std::min(139.f,width*.155f):std::min(193.f,width*.245f);
    }
    // Preserve ray intersections for a quick return, drop the phase cache.
    void trim(){ for(auto &frame:frames)std::vector<uint8_t>().swap(frame); }
    void discard(){
        canvas=0;
        std::vector<Cell>().swap(cells);
        std::vector<int>().swap(slots);
        trim();
    }
    void setWide(bool on){if(wide!=on){wide=on;canvas=0;}}
    void setDensity(int columns){
        if((columns==320 || columns==432 || columns==575 || columns==720 || columns==864) && density!=columns){
            density=columns;canvas=0;
        }
    }
    void draw(float width, float seconds, std::vector<Glyph>& grid, Atmosphere look={});
};
