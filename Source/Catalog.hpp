#pragma once
#include "Mode.h"

// Stable scene identifiers are persisted by macOS. The two historical
// desktop effects remain available, but only Orbit is in the native picker.
struct SceneSpec {
    Mode mode;
    const char *id;
    const char *title;
    const char *poster;
    int period;     // seconds, 0 means an unbounded animation
};
inline constexpr SceneSpec catalog[]={
    {Mode::BlackHole,"orbit","黑洞","Orbit",orbitSeconds},
    {Mode::Butterfly,"butterfly","蝶影",nullptr,0},
    {Mode::Rain,"rain","绿色代码雨",nullptr,0}
};
