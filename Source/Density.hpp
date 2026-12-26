#pragma once
#include "Mode.h"
#include <algorithm>

// Persistent scene numbers 0 and 1 are retired. Never shift the others.
inline Mode restoredMode(int value){
    return value>=2 && value<=int(Mode::Haoliang) ? Mode(value) : Mode::BlackHole;
}
struct Density {
    static constexpr int first=2, last=int(Mode::Haoliang), levels=4;
    static constexpr unsigned limit=1u<<(2*(last-first+1));
    unsigned bits=2u|(1u<<2)|(1u<<4)|(1u<<6)|(2u<<8);
    static int shift(Mode mode){return 2*(int(restoredMode(int(mode)))-first);}
    // Older preferences have zeroes in the new slots. Decode as Standard.
    static int code(Mode mode,int value){return value ^ int(isPaper(mode)||isAquarium(mode));}
    int get(Mode mode)const{return code(mode,(bits>>shift(mode))&3);}
    void set(Mode mode,int index){
        int offset=shift(mode);
        bits=(bits&~(3u<<offset))|(unsigned(code(mode,std::clamp(index,0,3)))<<offset);
    }
    int inkColumns()const{return 576+144*get(Mode::Inkwell);}
    static int aquariumColumns(int level){return 432+144*std::clamp(level,0,3);}
    static int paintingRows(int level){return 162+40*std::clamp(level,0,3);}
    static int orbitColumns(int level){
        constexpr int columns[]={432,575,720,864};
        return columns[std::clamp(level,0,3)];
    }
};
