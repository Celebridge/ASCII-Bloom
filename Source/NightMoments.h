#pragma once
#import <Foundation/Foundation.h>
#include "Mode.h"
#include <cmath>

// Three optional jump points in each uninterrupted timeline. Picking one
// never seeks the other works, including a different system lock screen.
struct NightMoment { const char *zh,*en; double time; };
inline constexpr NightMoment nightMoments[4][3]={
    {{"伞上听雨","Canopy",2.},{"猫来避雨","Visitor",23.5},{"雨歇","Lull",68.}},
    {{"沿途灯火","Town",0.},{"隧道倒影","Tunnel",32.5},{"会车","Passing train",55.2}},
    {{"鲸游近前","Approach",0.},{"近看胸鳍","Flipper",9.},{"摆尾","Tail",25.5}},
    {{"落雪","Snowfall",0.},{"鸟雀留痕","Footprints",16.},{"竹枝弹雪","Bamboo",25.8}}
};
inline constexpr int nightIndex(Mode mode){return int(mode)-int(Mode::Rain);}
inline NSString *const nightOffsetsKey=@"nocturneOffsets";
struct NightOffsets {
    double offset[4]={};
    void seek(Mode mode,double cursor,int moment){
        if(!isNocturne(mode) || moment<0 || moment>=3)return;
        int i=nightIndex(mode);
        offset[i]=std::fmod(nightMoments[i][moment].time-cursor,scenePeriod(mode));
    }
    float seconds(Mode mode,double cursor) const{
        double period=scenePeriod(mode);
        double t=std::fmod(cursor+offset[nightIndex(mode)],period);
        return float(t<0?t+period:t);
    }
    NSArray *record() const{
        return @[@(offset[0]),@(offset[1]),@(offset[2]),@(offset[3])];
    }
    bool restore(id value){
        if(![value isKindOfClass:NSArray.class] || [value count]!=4)return false;
        NSArray *a=value;
        for(int i=0;i<4;i++){
            if(![a[i] isKindOfClass:NSNumber.class] ||
               !(std::fabs([a[i] doubleValue])<scenePeriod(Mode(int(Mode::Rain)+i))))return false;
        }
        for(int i=0;i<4;i++)offset[i]=[a[i] doubleValue];
        return true;
    }
};
