#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <simd/simd.h>

namespace ink {
namespace butterfly {
using namespace simd;
struct Segment {
    float2 a,b,dir;
    float radius,pressure,start,end;
};
constexpr float begin=75.28f;
inline const auto &path(){
    // Four wings, body and feelers in drawing coordinates. The final four
    // numbers of each cubic specify the nib radius along the curve.
    static const auto segments=[]{
        constexpr float4 strokes[][3]={
          {{586,617, 617,474},{558,326, 460,240},{4,17,32,22}},
          {{460,240, 405,194},{355,286, 359,385},{22,32,22,14}},
          {{359,385, 360,433},{312,449, 315,504},{14,8,16,22}},
          {{315,504, 322,613},{447,591, 518,663},{22,21,13,3}},
          {{378,591, 300,587},{271,667, 300,715},{8,13,23,17}},
          {{300,715, 311,816},{430,750, 469,730},{17,29,15,5}},
          {{606,638, 735,581},{952,578, 1061,659},{5,16,38,26}},
          {{1061,659, 1142,724},{1040,748, 978,803},{26,38,15,16}},
          {{978,803, 932,843},{891,831, 842,879},{16,16,12,18}},
          {{842,879, 801,918},{762,900, 729,879},{18,21,16,13}},
          {{729,879, 647,838},{563,759, 537,704},{14,19,15,5}},
          {{729,879, 744,971},{600,1017, 535,957},{12,20,24,23}},
          {{535,957, 423,914},{470,802, 526,708},{23,28,12,3}},
          {{620,604, 579,622},{505,701, 469,750},{17,27,16,2}},
          {{621,594, 631,546},{644,502, 668,491},{7,10,9,13}},
          {{627,597, 649,571},{692,530, 726,533},{7,9,9,13}}
        };
        constexpr float span[]={.37,.30,.18,.33,.24,.26,.52,.32,.20,.14,.28,.31,.33,.42,.21,.22};
        constexpr float gap[]={0.,0.,0.,0.,.17,0.,.28,0.,0.,0.,0.,.17,0.,.21,.16,.10};
        constexpr int steps=14;
        std::array<Segment,std::size(strokes)*steps> result{};
        float t=begin;
        auto paper=[](float2 p){return float2{113,327}+(p-float2{684,606})*.065f;};
        for(size_t i=0;i<std::size(strokes);i++){
            t+=gap[i];
            float4 a=strokes[i][0],b=strokes[i][1],w=strokes[i][2];
            float2 prev=paper(a.xy);
            float pressure=i>=14?.93f:(i==4||i==5||i==11||i==12)?.72f:.96f;
            for(int j=1;j<=steps;j++){
                float z=float(j)/steps,v=1-z;
                float4 basis={v*v*v,3*v*v*z,3*v*z*z,z*z*z};
                float2 end=paper(a.xy*basis.x+a.zw*basis.y+b.xy*basis.z+b.zw*basis.w);
                result[i*steps+j-1]={prev,end,normalize(end-prev),dot(w,basis)*.065f,pressure,
                                     t+span[i]*(j-1)/steps,t+span[i]*z};
                prev=end;
            }
            t+=span[i];
        }
        return result;
    }();
    return segments;
}
}

// Bake once per grid or visibility change. The existing wash pass can then
// lift exactly the part written at lock time, including an unfinished wing.
inline void paintButterfly(uint16_t *table,int w,int h){
    using namespace simd;
    float2 pitch={720.f/w,405.f/h};
    float feather=.68f*864/w;
    for(const auto &s:butterfly::path()){
        float extent=s.radius+feather+.2f;
        float2 lo=max(float2{0,0},(min(s.a,s.b)-extent)/pitch);
        float2 hi=min(float2{float(w-1),float(h-1)},(max(s.a,s.b)+extent)/pitch);
        for(int y=lo.y;y<=hi.y;y++)for(int x=lo.x;x<=hi.x;x++){
            float2 p=(float2{float(x),float(y)}+.5f)*pitch;
            float u=std::clamp(dot(p-s.a,s.dir)/distance(s.a,s.b),0.f,1.f);
            float2 d=p-(s.a+(s.b-s.a)*u);
            float across=dot(d,float2{s.dir.y,-s.dir.x});
            float grain=std::sin(across*26.46f+.215f*(p.x+p.y));
            float r=s.radius+.5f*std::max(0.f,feather-.68f);
            float v=std::clamp(.5f+(r-length(d)-.11f*grain)/(2*feather),0.f,1.f);
            float value=s.pressure*v*v*(3-2*v)*(.93f+.07f*grain);
            auto *cell=table+2*(y*w+x);
            if(value*65535>cell[0]){
                cell[0]=uint16_t(value*65535);
                cell[1]=uint16_t((s.start+(s.end-s.start)*u)*600);
            }
        }
    }
}

// Short directional disturbances along the nib trajectory, in the same
// 360 x 203 field as the scroll. No work while holding the finished page.
inline void brushWake(uint8_t *field,float t){
    using namespace simd;
    if(t<butterfly::begin || t>butterfly::path().back().end+2.4f)return;
    for(size_t i=1;i<butterfly::path().size();i+=2){
        const auto &s=butterfly::path()[i];
        float age=t-s.end;
        if(age<0)break;
        if(age>2.4f)continue;
        float2 center=s.b+s.dir*(age*5.2f);
        int radius=int(19*age+10);
        int cx=int(center.x*.5f),cy=int(center.y*.5f);
        float strength=8.f*std::exp(-1.4f*age)*std::min(1.f,age*12);
        for(int y=std::max(0,cy-radius);y<=std::min(202,cy+radius);y++)
            for(int x=std::max(0,cx-radius);x<=std::min(359,cx+radius);x++){
                float2 d=float2{2.f*x+1,2.f*y+1}-center;
                float r=length(d-s.dir*(.42f*dot(d,s.dir)))-age*20.8f;
                if(std::abs(r)>11)continue;
                auto &v=field[2*(360*y+x)];
                v=uint8_t(std::clamp(int(v)+int(std::round(strength*std::exp(-.028f*r*r)*std::sin(.69f*r))),0,255));
            }
    }
}
}
