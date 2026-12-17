#pragma once
#include "Mode.h"
#include <simd/simd.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace harbour::water {
// Each mode completes a whole number of cycles in one painting loop.
// Solve for the matching wavelength instead of rounding the wave speed.
constexpr float turn=6.28318530718f, gravity=9.81f, depth=6.f;
struct Band {int cycles; float slopeWeight;};
constexpr Band bands[]={{4,.11f},{5,.15f},{6,.19f},{7,.23f},{8,.27f},{9,.31f},
    {10,.36f},{11,.39f},{12,.39f},{13,.40f},{14,.38f},{16,.35f},{17,.32f},
    {19,.25f},{21,.20f},{23,.14f}};
constexpr int count=std::size(bands);
inline double wavenumber(int n){
    const double omega=n*double(turn)/wavePeriod;
    double lo=0,hi=omega*omega/gravity+1/depth;
    for(int j=0;j<34;j++){
        double k=.5*(lo+hi);
        if(gravity*k*std::tanh(k*depth)<omega*omega)lo=k;else hi=k;
    }
    return .5*(lo+hi);
}
struct Clock {
    float c[count],s[count];
    explicit Clock(float q){
        for(int j=0;j<count;j++){
            float phi=bands[j].cycles*q;
            c[j]=cosf(phi)-1.f;
            s[j]=sinf(phi);
        }
    }
};
// Four channels are horizontal orbit, height and two components of the slope.
// Sum directions of identical temporal frequency before storing the result.
// Only water cells allocate this cache. Time sampling is stateless.
struct Sample {
    struct Term {simd_half4 a,b;};
    Term terms[count];
    simd_float4 origin;
    simd_float4 change(const Clock &at) const {
        simd_float4 value={};
        for(int j=0;j<count;j++){
            value+=__builtin_convertvector(terms[j].a,simd_float4)*at.c[j]
                  +__builtin_convertvector(terms[j].b,simd_float4)*at.s[j];
        }
        return value;
    }
};
struct Spectrum {
    struct Ray {float kx,kz,phase,weight;simd_float4 amplitude;};
    Ray rays[count][3];
    Spectrum(){
        // Three spreads around an incoming breeze, a cross current and the
        // weaker reflected train. A fixed seed keeps re-acquired layers in sync.
        unsigned seed=1872;
        auto uniform=[&](){
            seed=seed*1664525u+1013904223u;
            return float(seed>>8)*(1.f/16777216);
        };
        for(int i=0;i<count;i++){
            float k=float(wavenumber(bands[i].cycles));
            for(int j=0;j<3;j++){
                float angle=(j==0?.27f:(j==1?-.73f:3.02f))+(uniform()-.5f)*(j==0?1.15f:1.67f);
                float u=sinf(angle),v=cosf(angle);
                float amplitude=bands[i].slopeWeight*(j==0?.80f:(j==1?.52f:.31f));
                rays[i][j]={k*u,k*v,uniform()*turn,amplitude,
                    {u/(k*tanhf(k*depth)),1/k,u,v}};
            }
        }
    }
    Sample project(float x,float y,float step) const {
        // A shallow perspective view of an imagined harbour in metres.
        // Shorten wavelengths toward the far shore and filter sub-cell waves.
        float inv=1.f/(1+.00122f*(y-728));
        float X=.031f*(x-645)*inv,Z=.064f*(y-728)*inv;
        float gust=.88f+.095f*sinf(.49f*X+.25f*Z)+.08f*cosf(.74f*Z-.33f*X);
        Sample sample{};
        for(int i=0;i<count;i++){
            simd_float4 a={},b={};
            for(auto &r:rays[i]){
                float dy=(r.kz*.064f*inv-r.kx*.00122f*X)*inv*step;
                float dx=r.kx*.031f*inv*step*.625f;
                float filter=std::clamp((2.76f-std::max(fabsf(dy),fabsf(dx)))*.82f,0.f,1.f);
                float spatial=r.kx*X+r.kz*Z+r.phase;
                float weight=r.weight*gust*filter*filter*(3-2*filter);
                float cs=weight*cosf(spatial),sn=weight*sinf(spatial);
                a+=r.amplitude*simd_float4{sn,cs,-sn,-sn};
                b+=r.amplitude*simd_float4{-cs,sn,cs,cs};
            }
            sample.terms[i]={__builtin_convertvector(a,simd_half4),__builtin_convertvector(b,simd_half4)};
            sample.origin+=a;
        }
        return sample;
    }
};
}
