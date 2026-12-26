#include <metal_stdlib>
using namespace metal;

struct PaperFrame {
    float time, phase, aspect, quiet, wake, progress, lift;
    uint panel;
};
inline half4 paperCell(char symbol,float ground,float ink,float tint=0.f){
    return half4(half(symbol-32)/255.h,half(ground),half(ink),half(tint));
}
struct PaperCanvas { float4 position [[position]]; float2 uv; };
vertex PaperCanvas paperVertex(uint i [[vertex_id]]){
    float2 p=float2(i==1?2:0,i==2?2:0);
    return {float4(p*float2(2,-2)+float2(-1,1),0,1),p};
}
// Exactly one character and two tones per grid site. No access to the
// museum scan or to the paper geometry in the display-resolution pass.
fragment half4 paperLetter(PaperCanvas in [[stage_in]], constant float2 &settings [[buffer(0)]],
                          texture2d<half> font [[texture(0)]],texture2d<half,access::read> cells [[texture(1)]]){
    float2 uv=in.uv*float2(cells.get_width(),cells.get_height());
    half4 cell=cells.read(uint2(uv));
    uint idx=uint(cell.x*255.h+.5h);
    float2 p=float2(idx%16,idx/16)+.5f+(fract(uv)-.5f)*float2(.38f,.61f);
    constexpr sampler s(coord::normalized,filter::linear,mip_filter::linear);
    half mask=font.sample(s,p/float2(16,6),level(settings.y)).r;
    half value=mix(cell.g,cell.b,mask);
    half3 hue=mix(half3(1.h,.982h,.946h),half3(1.h,.726h,.443h),cell.a);
    return half4(value*half(settings.x)*hue,1);
}
