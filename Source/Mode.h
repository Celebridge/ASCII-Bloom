#pragma once
#include "Lens.hpp"

// Values are also used by the preview command and stored in user preferences.
enum class Mode : int { BlackHole=2, Kanagawa=3, Starry=4, Sunrise=5, Inkwell=6, Dragons=7, Crane=8,
                        Amber=9, Creek=10, Garden=11, Arowana=12, Haoliang=13, Studio=14,
                        Rain=15, Train=16, Whale=17, Snow=18 };
constexpr Mode lastMode=Mode::Snow;
constexpr bool isNocturne(Mode m){return m>=Mode::Rain && m<=Mode::Snow;}
constexpr bool isAquarium(Mode m){return m>=Mode::Amber && m<=Mode::Studio;}
constexpr bool isPaper(Mode mode){ return mode==Mode::Dragons || mode==Mode::Crane; }
constexpr bool isPainting(Mode mode) { return isPaper(mode) || mode==Mode::Inkwell || mode==Mode::Kanagawa || mode==Mode::Starry || mode==Mode::Sunrise; }
constexpr int orbitSeconds = 16;
constexpr double goldenFraction=0.6180339887498948482;
constexpr int defaultWavePercent=25;
constexpr int dragonCount=9, defaultDragon=7;
constexpr double dragonPeriod=36., cranePeriod=72.;
constexpr double waveKeySecond=10.;
constexpr double wavePeriod=waveKeySecond/goldenFraction;

constexpr double scenePeriod(Mode m){
    if(isAquarium(m))return 0.; // continuous media clock, including pauses
    if(isNocturne(m))return m==Mode::Rain?90.:m==Mode::Train?96.:m==Mode::Whale?180.:120.;
    return m==Mode::BlackHole ? orbitSeconds : m==Mode::Inkwell ? 88. :
           m==Mode::Dragons ? dragonPeriod : m==Mode::Crane ? cranePeriod : wavePeriod;
}
constexpr double stillSecond(Mode m){
    return m==Mode::Inkwell ? 78. : isPaper(m) ? scenePeriod(m)*goldenFraction : waveKeySecond;
}

// One tick per frame at half speed, two at standard, three at 1.5x.
constexpr int orbitTicksPerSecond = 48;
constexpr int orbitTicks = orbitSeconds*orbitTicksPerSecond;

// Scene-independent emphasis. A scene decides how to interpret these values.
struct Atmosphere { float lift=0, quiet=0, wake=0, progress=0; lens::Visit trip{}; };
