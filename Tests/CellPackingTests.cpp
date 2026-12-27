#include "Aquarium/Tank.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
#include <cstdio>
#include <memory>
#include <vector>

__attribute__((noinline)) static uint8_t reference(float value){
    return uint8_t(std::clamp(value,0.f,1.f)*255.f+.5f);
}
template<int W> static void check(){
    const auto bed=std::make_unique<aquarium::PortraitBed<W>>();
    constexpr int n=aquarium::PortraitBed<W>::N;
    // Sweep both sides of every half-step on small buffers, including
    // ragged ends. One full-size grid already spans all channel values.
    for(int offset=-4;offset<263;offset+=(n>4096?267:1)){
        for(int k=0;k<n;k++){
            bed->symbol[k]=uint8_t(k+offset+4);
            const float limit=(offset+k%256+.5f)/255.f;
            bed->rgb[3*k]=std::nextafter(limit,-INFINITY);
            bed->rgb[3*k+1]=limit;
            bed->rgb[3*k+2]=std::nextafter(limit,INFINITY);
        }
        bed->rgb[0]=std::numeric_limits<float>::max();
        bed->rgb[1]=std::numeric_limits<float>::lowest();
        bed->rgb[2]=-0.f;
        const std::vector<float> source(bed->rgb,bed->rgb+3*n);
        const auto cells=bed->packRGB();
        assert(cells==bed->cells);
        for(int k=0;k<n;k++){
            assert(cells[4*k]==bed->symbol[k]);
            for(int c=0;c<3;c++)assert(cells[4*k+1+c]==reference(source[3*k+c]));
        }
        assert(!std::memcmp(bed->rgb,source.data(),3*n*sizeof(float)));
    }
}
int main(){
    check<7>();
    check<16>();
    check<37>();
    check<43>();
    check<53>();
    check<1008>();
    check<1152>();
    puts("Glyphs, RGB rounding and incomplete packing blocks verified.");
}
