#pragma once
#include <simd/simd.h>

// All distances are in a 1080-unit canvas, with y increasing downwards.
struct Glyph {
    simd_float4 position; // x, y, font size, character index
    simd_float4 ink;      // RGB and scene-specific halo or background
};
