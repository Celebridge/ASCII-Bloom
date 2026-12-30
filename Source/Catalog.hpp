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
    {Mode::Crane,"crane","纸鹤","Crane",cranePeriod},
    {Mode::Amber,"amber","旧缸","Amber",0},
    {Mode::Creek,"creek","浅溪","Creek",0},
    {Mode::Garden,"garden","青谷","Garden",0},
    {Mode::Arowana,"arowana","裸缸·龙鱼","Arowana",0},
    {Mode::Haoliang,"haoliang","濠梁·黑尾大勾","Haoliang",0},
    {Mode::Studio,"studio","我的鱼缸","Studio",0},
    {Mode::Rain,"rain","听雨","Rain",scenePeriod(Mode::Rain)},
    {Mode::Train,"train","夜行列车","Train",scenePeriod(Mode::Train)},
    {Mode::Whale,"whale","鲸游","Whale",scenePeriod(Mode::Whale)},
    {Mode::Snow,"snow","雪落无声","Snow",scenePeriod(Mode::Snow)}
};

// Only offer finished works. Keep the full ID table above so an existing
// macOS assignment, stored density or offline study keeps its meaning.
inline constexpr Mode libraryOrder[]={
    Mode::BlackHole, Mode::Kanagawa, Mode::Starry, Mode::Sunrise,
    Mode::Inkwell, Mode::Dragons, Mode::Crane, Mode::Train,
    Mode::Amber, Mode::Creek, Mode::Garden, Mode::Arowana, Mode::Haoliang, Mode::Studio
};
constexpr const SceneSpec& sceneSpec(Mode mode){return catalog[int(mode)-int(Mode::BlackHole)];}
constexpr bool inLibrary(Mode mode){
    for(auto available:libraryOrder)if(available==mode)return true;
    return false;
}
