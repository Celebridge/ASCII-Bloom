#pragma once
#include "Mode.h"
#include <array>
#include <cstddef>

namespace scroll {
// The viewport is 1600 x 900 in the 30020 x 1116 scan. Keep extra pigment
// around it for wider displays and for samples at the margins of the waves.
constexpr int width=2560, height=960, top=51;
constexpr size_t bytes=size_t(width)*height;
constexpr std::array<int,dragonCount> left={
    27110,25135,23585,20640,18982,17790,14261,11637,9860
};
constexpr int select(int number){
    return number>=1 && number<=dragonCount ? number : defaultDragon;
}
}
