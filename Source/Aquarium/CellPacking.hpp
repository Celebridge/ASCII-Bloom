#pragma once

#ifdef __aarch64__
#include <arm_neon.h>
#include <cstdint>

namespace aquarium {
inline uint16x4_t quantizeChannels(float32x4_t value){
    const auto clamped=vminq_f32(vmaxq_f32(value,vdupq_n_f32(0.f)),vdupq_n_f32(1.f));
    return vmovn_u32(vcvtq_u32_f32(clamped*255.f+.5f));
}

// The renderer keeps RGB together in memory. Interleave the glyphs with
// the quantized channels when writing the texture, 16 cells at a time.
inline void packCellBlock(const uint8_t* glyphs,const float* colors,uint8_t* cells){
    const auto a=vld3q_f32(colors);
    const auto b=vld3q_f32(colors+12);
    const auto c=vld3q_f32(colors+24);
    const auto d=vld3q_f32(colors+36);
    uint8x16x4_t packed;
    packed.val[0]=vld1q_u8(glyphs);
    for(int channel=0;channel<3;channel++){
        const auto low=vmovn_u16(vcombine_u16(quantizeChannels(a.val[channel]),quantizeChannels(b.val[channel])));
        const auto high=vmovn_u16(vcombine_u16(quantizeChannels(c.val[channel]),quantizeChannels(d.val[channel])));
        packed.val[1+channel]=vcombine_u8(low,high);
    }
    vst4q_u8(cells,packed);
}
}
#endif
