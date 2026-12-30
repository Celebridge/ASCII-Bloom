#pragma once
#include "Mode.h"
#include <algorithm>

// Persistent scene numbers 0 and 1 are retired. Never shift the others.
inline Mode restoredMode(int value){
    return value>=2 && value<=int(lastMode) ? Mode(value) : Mode::BlackHole;
}
struct Density {
    static constexpr int first=2, last=int(lastMode), levels=4;
    // Preserve the entire 1.15 word. Bits 26–31 are the aquarium fine
    // flags, so the first new two-bit slot must start at 32, not 26.
    static constexpr unsigned portraitBit=1u<<26;
    static constexpr long long limit=1LL<<40;
    static constexpr int aquariumLevels=6;
    static constexpr unsigned fineBit(Mode mode){
        return !isAquarium(mode)?0u:mode==Mode::Studio?portraitBit:
            (portraitBit<<(int(mode)-int(Mode::Amber)+1));
    }
    unsigned long long bits=2u|(1u<<2)|(1u<<4)|(1u<<6)|(2u<<8);
    static int shift(Mode mode){
        return isNocturne(mode)?32+2*(int(mode)-int(Mode::Rain)):2*(int(restoredMode(int(mode)))-first);
    }
    // Older preferences have zeroes in the new slots. Decode as Standard.
    static int code(Mode mode,int value){return value ^ int(isPaper(mode)||isAquarium(mode)||isNocturne(mode));}
    int get(Mode mode)const{
        int val=code(mode,(bits>>shift(mode))&3);
        return (bits&fineBit(mode))?4+(val&1):val;
    }
    void set(Mode mode,int index){
        int offset=shift(mode);
        int value=std::clamp(index,0,isAquarium(mode)?aquariumLevels-1:levels-1);
        unsigned long long high=fineBit(mode);
        bits=(bits&~high)|(value>=levels?high:0u);
        bits=(bits&~(3ULL<<offset))|((code(mode,value&3)*1ULL)<<offset);
    }
    int inkColumns()const{return 576+144*get(Mode::Inkwell);}
    static int aquariumColumns(int level){return 432+144*std::clamp(level,0,aquariumLevels-1);}
    static int paintingRows(int level){return 162+40*std::clamp(level,0,3);}
    static int orbitColumns(int level){
        constexpr int columns[]={432,575,720,864};
        return columns[std::clamp(level,0,3)];
    }
};
