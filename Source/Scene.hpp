#pragma once
#include "Density.hpp"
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


class Scene {
    Orbit orbit;
    Kanagawa wave;
    Starry night;
    harbour::Sunrise port;
    std::vector<Glyph> orbitFrame, waveFrame;
    Mode retained{};
public:
    // Retain one projection so alternating between two works stays fast.
    // Once a third work is chosen, release older grids and pigment scans.
    void trim(Mode previous,Mode next){
        if(retained!=next){
            if(retained==Mode::BlackHole){orbit.discard();std::vector<Glyph>().swap(orbitFrame);}
            if(retained==Mode::Kanagawa){wave.discard();std::vector<Glyph>().swap(waveFrame);}
            if(retained==Mode::Starry)night.discard();
            if(retained==Mode::Sunrise)port.discard();
        }
        retained=previous;
        if(previous==Mode::BlackHole)orbit.trim();
        if(previous==Mode::Kanagawa)wave.trim();
    }
    void density(Mode mode,int level){
        switch(mode){
            case Mode::BlackHole: orbit.setDensity(Density::orbitColumns(level));break;
            case Mode::Kanagawa: wave.setLevel(level);break;
            case Mode::Starry: night.setRows(Density::paintingRows(level));break;
            case Mode::Sunrise: port.setRows(Density::paintingRows(level));break;
            case Mode::Amber: case Mode::Creek: case Mode::Garden: case Mode::Arowana: case Mode::Haoliang: case Mode::Studio:
            case Mode::Dragons: case Mode::Crane:
            case Mode::Rain: case Mode::Train: case Mode::Whale: case Mode::Snow:
            case Mode::Inkwell: break; // dedicated compute pipeline
        }
    }
    int rows(Mode m)const{return m==Mode::Starry?night.rowCount():port.rowCount();}
    Kanagawa::Layout waveLayout()const{return wave.layout;}
    float shadow(float width)const{return orbit.shadow(width);}
    void setWideDisc(bool on){orbit.setWide(on);}
    void setOrbitDensity(int columns){orbit.setDensity(columns);}
    int sunriseColumns() const {return port.columns();}
    void setSunriseSource(const std::string& path){ port.setSource(path); }
    void setStarrySource(const std::string &path){ night.setSource(path); }
    void setWavePercent(int value) { wave.setPercent(value); }
    void setWaveSource(const std::string &path){ wave.setSource(path); }
    const std::vector<Glyph>& draw(float width, float time, Mode mode, Atmosphere look={}, harbour::Morning morning={}) {
        if (mode==Mode::Sunrise) return port.draw(width,time,morning);
        if (mode==Mode::Starry) return night.draw(width,time);
        if (mode==Mode::Kanagawa) { wave.draw(width,time,waveFrame); return waveFrame; }
        if (mode==Mode::BlackHole) { orbit.draw(width,time,orbitFrame,look); return orbitFrame; }
        static const std::vector<Glyph> empty;return empty;
    }
};
