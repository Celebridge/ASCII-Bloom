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
        float radius, angle, weight;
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
    uint8_t evaluate(const Cell& cell,float angle) const;
    void trace(float width, std::vector<Glyph>& grid);
public:
    void draw(float width, float seconds, std::vector<Glyph>& grid, Atmosphere look={});
};
