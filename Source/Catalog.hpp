#pragma once
#include "Mode.h"

// Stable scene identifiers are persisted by macOS.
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
    {Mode::Inkwell,"inkwell","中秋帖","Inkwell",88},
    {Mode::Dragons,"dragons","九龙图","Dragons",dragonPeriod},
    {Mode::Crane,"crane","纸鹤","Crane",cranePeriod}
};
