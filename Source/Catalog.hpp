#pragma once
#include "Mode.h"

// Stable scene identifiers are persisted by macOS. The two historical
// desktop effects remain available, but only scenes with a poster appear in the system picker.
struct SceneSpec {
    Mode mode;
    const char *id;
    const char *title;
    const char *poster;
    double period;     // seconds, 0 means an unbounded animation
};
inline constexpr SceneSpec catalog[]={
    {Mode::BlackHole,"orbit","黑洞","Orbit",orbitSeconds},
    {Mode::Kanagawa,"kanagawa","神奈川冲浪里","Kanagawa",wavePeriod},
    {Mode::Starry,"starry","星月夜","Starry",wavePeriod},
    {Mode::Sunrise,"sunrise","日出·印象","Sunrise",wavePeriod},
    {Mode::Butterfly,"butterfly","蝶影",nullptr,0},
    {Mode::Rain,"rain","绿色代码雨",nullptr,0}
};
