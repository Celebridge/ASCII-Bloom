#pragma once
#include "Mode.h"
#include "Orbit.hpp"
#include "Kanagawa.hpp"
#include "Starry.hpp"
#include "Sunrise.hpp"

#include <CoreGraphics/CoreGraphics.h>
#include <simd/simd.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

struct WingPoint { float x, y, value; uint32_t id; };

class Scene {
    Orbit orbit;
    Kanagawa wave;
    Starry night;
    harbour::Sunrise port;
    std::vector<WingPoint> wing;
    std::vector<Glyph> frame, orbitFrame, waveFrame;
    void buildWing();
    void rain(float width, float time, bool green);
    void butterfly(float width, float time);
    void put(float x, float y, float size, char c, simd_float3 rgb, float halo = 1) {
        frame.push_back({{x,y,size,float(c-32)}, {rgb.x,rgb.y,rgb.z,halo}});
    }
public:
    Kanagawa::Layout waveLayout()const{return wave.layout;}
    float shadow(float width)const{return orbit.shadow(width);}
    void setWideDisc(bool on){orbit.setWide(on);}
    void setOrbitDensity(int columns){orbit.setDensity(columns);}
    int sunriseColumns() const {return port.columns();}
    void setSunriseSource(const std::string& path){ port.setSource(path); }
    void setStarrySource(const std::string &path){ night.setSource(path); }
    void setWavePercent(int value) { wave.setPercent(value); }
    void setWaveSource(const std::string &path){ wave.setSource(path); }
    Scene() { frame.reserve(20000); buildWing(); }
    const std::vector<Glyph>& draw(float width, float time, Mode mode, Atmosphere look={}, harbour::Morning morning={}) {
        if (mode==Mode::Sunrise) return port.draw(width,time,morning);
        if (mode==Mode::Starry) return night.draw(width,time);
        if (mode==Mode::Kanagawa) { wave.draw(width,time,waveFrame); return waveFrame; }
        if (mode==Mode::BlackHole) { orbit.draw(width,time,orbitFrame,look); return orbitFrame; }
        bool green=(mode==Mode::Rain);
        frame.clear();
        rain(width, time, green);
        if (!green) butterfly(width,time);
        return frame;
    }
};
