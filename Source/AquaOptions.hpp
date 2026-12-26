#pragma once
#include "Mode.h"

// Stored in the app and the native provider. Only the three landscaped
// tanks have a close view. Unassigned bits are reserved for future hosts.
struct AquaOptions {
    int strain=0;
    bool pointer=false;
    unsigned closeups=0;
    static constexpr unsigned bit(Mode mode){
        return (mode>=Mode::Amber && mode<=Mode::Garden) ? 1u<<(int(mode)-int(Mode::Amber)) : 0u;
    }
    bool close(Mode mode)const{return (closeups & bit(mode))!=0;}
    void setClose(Mode mode,bool active){
        if(active) closeups|=bit(mode);
        else closeups&=~bit(mode);
    }
    unsigned packed()const{
        return ((strain>=0 && strain<=2)?unsigned(strain):0u) |
            (pointer?8u:0u) | ((closeups&7u)<<4);
    }
    static bool valid(unsigned bits){return bits<128 && !(bits&4u) && (bits&3u)!=3;}
    static AquaOptions decode(unsigned bits){
        if(!valid(bits))return {};
        return {int(bits&3u),bool(bits&8u),bits>>4};
    }
};

// Action times refer to the same media clock as the artwork. No cursor
// position, screen coordinate or transient action goes into preferences.
struct AquaCue {
    int scene=0;
    double show=-1e12,knock=-1e12;
    void trigger(Mode mode,bool isShow,double mediaSeconds){
        if(!isAquarium(mode))return;
        if(scene!=int(mode)){scene=int(mode);show=knock=-1e12;}
        (isShow?show:knock)=mediaSeconds;
    }
};
