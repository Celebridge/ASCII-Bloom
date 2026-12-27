#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
namespace aquarium {
using std::abs;
constexpr int MX=2, MY=3;
constexpr int rowsFor(int w){return (w*35+50)/100;}
constexpr double ar=16./9.,eye=1.62,centre=.451,pi=3.141592653589793,tau=2*pi;
constexpr double exhibitEye=1.30;
struct V{double v[3]; double& operator[](int i){return v[i];} double operator[](int i)const{return v[i];}};
static inline double min(double a,double b){return a<b?a:b;}
static inline double max(double a,double b){return a>b?a:b;}
static inline double min(double a,double b,double c){return min(a,min(b,c));}
static inline double max(double a,double b,double c){return max(a,max(b,c));}
static inline double clip(double x,double lo=0,double hi=1){return min(hi,max(lo,x));}
static inline double sq(double x){return x*x;}
static inline double mix(double x,double y,double a){return x+(y-x)*a;}
static inline double signum(double x){return (x>0)-(x<0);}
static inline double fade(double a,double b,double v){const double t=clip((v-a)/(b-a));return t*t*(3-2*t);}
constexpr int code(char c){return int(c)-32;}
template<int n> static inline uint8_t pick(const char (&s)[n],double x){return code(s[int(clip((n-1)*x,0,n-2))]);}
static constexpr char ramp[]=" .,:-;~=+rvi!tsc7xCuojxw4nO95N8%#@";
static inline uint32_t hash32(uint32_t n){
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;return n;
}
static inline double grainAt(int k){return (hash32(k)&65535)/65535.;}
}
