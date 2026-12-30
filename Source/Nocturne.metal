#include <metal_stdlib>
using namespace metal;

// A scene evaluates once per character. The output pass has no access
// to the geometry, the noise functions, or the animation clock.
struct NightFrame {
    float time, period, aspect, quiet, wake, progress, lift;
};
struct NightCell {
    char symbol;
    float3 ground, ink;
};
inline NightCell nightCell(char symbol, float3 ground, float3 ink) {
    return {symbol,ground,ink};
}
inline NightCell nightTone(float3 rgb,float detail=1.f,float grain=0.f) {
    constexpr char ramp[]=" .:-~;!|+=cxi%ouwea#@M";
    // Approximate coverage of each Menlo Bold mask in the atlas' .38 x .61
    // sample window. Vary the type on a stationary grain, not with time.
    constexpr float coverage[]={0,.049,.097,.113,.119,.126,.133,.169,.185,.198,.218,
                                .252,.261,.253,.284,.284,.299,.309,.316,.373,.416,.423};
    rgb=saturate(rgb);
    float value=max(max(rgb.r,rgb.g),rgb.b);
    int i=int(clamp(sqrt(value)*float(sizeof(ramp)-2)+.5f+4.1f*grain,0.f,float(sizeof(ramp)-2)));
    float area=coverage[i];
    float3 delta=min(rgb*1.58f*detail,1.f-rgb);
    return nightCell(ramp[i],rgb-delta*(area/(1.f-area)),rgb+delta);
}

#if BLOOM_TRAIN
inline NightCell night(float2 uv, float2 stepUV, constant NightFrame &f,texture2d<half> cabin);
#else
inline NightCell night(float2 uv, float2 stepUV, constant NightFrame &f);
#endif
inline uint nightPack(float3 color) {
    uint3 c=uint3(saturate(color)*255.f+.5f);
    return c.x|(c.y<<8)|(c.z<<16);
}
kernel void nightCells(texture2d<uint,access::write> cells [[texture(0)]],
#if BLOOM_TRAIN
                       texture2d<half> cabin [[texture(1)]],
#endif
                       constant NightFrame &f [[buffer(0)]], uint2 id [[thread_position_in_grid]]) {
    uint2 size=uint2(cells.get_width(),cells.get_height());
    if(any(id>=size))return;
    float2 stepUV=1.f/float2(size);
    float2 uv=(float2(id)+.5f)*stepUV;
#if BLOOM_TRAIN
    NightCell cell=night(uv,stepUV,f,cabin);
#else
    NightCell cell=night(uv,stepUV,f);
#endif
    float clock=1.f-smoothstep(.025f,.36f,abs(uv.x-.5f));
    float ends=1.f-smoothstep(.08f,.41f,min(uv.y,1.f-uv.y));
    float light=1.f-f.quiet*(.10f+.43f*clock*ends)+.07f*f.lift+.09f*f.wake;
    uint idx=uint(clamp(int(cell.symbol)-32,0,94));
    cells.write(uint4(nightPack(cell.ground*light)|(idx<<24),nightPack(cell.ink*light),0,0),id);
}

struct NightCanvas { float4 position [[position]]; float2 uv; };
vertex NightCanvas nightVertex(uint i [[vertex_id]]) {
    float2 p=float2(i==1?2:0,i==2?2:0);
    return {float4(p*float2(2,-2)+float2(-1,1),0,1),p};
}
inline half3 nightRGB(uint packed) {
    return half3(uint3(packed,packed>>8,packed>>16)&255u)*(1.h/255.h);
}
fragment half4 nightLetter(NightCanvas in [[stage_in]], constant float2 &settings [[buffer(0)]],
                           texture2d<half> atlas [[texture(0)]], texture2d<uint,access::read> cells [[texture(1)]]) {
    float2 pos=in.uv*float2(cells.get_width(),cells.get_height());
    uint2 pair=cells.read(uint2(pos)).rg;
    uint idx=pair.x>>24;
    float2 uv=(float2(idx%16,idx/16)+.5f+(fract(pos)-.5f)*float2(.38f,.61f))/float2(16,6);
    constexpr sampler s(coord::normalized,filter::linear,mip_filter::linear);
    half mask=atlas.sample(s,uv,level(settings.y)).r;
    return half4(mix(nightRGB(pair.x),nightRGB(pair.y),mask)*half(settings.x),1);
}
