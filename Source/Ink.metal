#include <metal_stdlib>
using namespace metal;
struct Glyph { float4 position; float4 ink; };
struct Settings { float width; float mode; float brightness; float spare; };
struct Pixel {
    float4 position [[position]];
    float2 uv;
    float2 local;
    float4 ink [[flat]];
};
struct Canvas { float4 position [[position]]; float2 uv; };

vertex Canvas background(uint i [[vertex_id]]) {
    float2 p = float2(i==1 ? 2 : 0, i==2 ? 2 : 0);
    return {float4(p*float2(2,-2)+float2(-1,1),0,1),p};
}
fragment half4 wash(Canvas in [[stage_in]], constant Settings &s [[buffer(0)]]) {
    if(s.mode>3.5)return half4(.027h,.055h,.12h,1);
    if(s.mode>2.5)return half4(.945h,.875h,.737h,1);
    if(s.mode>1.5) {
        // Fixed paper colour and stationary shadow. No animated texture.
        float radius=min(193.f,s.width*.245f);
        float2 p=(in.uv-float2(.5f,.5f))*float2(s.width,1080.f)+float2(0,8);
        float shadow=smoothstep(1.0f,1.57f,length(p)/radius);
        return half4(half3(mix(float3(5),float3(34,33,31),shadow)/255.f),1);
    }
    float2 d=(in.uv-float2(.476,.5))*float2(s.width/1080,1);
    float g=exp2(-6.2*dot(d,d));
    float3 bg = float3(.008,.014,.043);
    bg += mix(float3(.008,.068,.104),float3(.058,.012,.085),smoothstep(-.3,.35,d.y))*g;
    if(s.mode>0.5) bg=float3(.004,.014,.015)+float3(.001,.031,.017)*g;
    return half4(half3(bg*s.brightness),1);
}
vertex Pixel glyphVertex(uint vert [[vertex_id]],uint instance [[instance_id]],
                         constant Settings &s [[buffer(0)]],
                         device const Glyph *glyphs [[buffer(1)]]) {
    Glyph a = glyphs[instance];
    uint idx = uint(a.position.w);
    float2 uv = float2(vert&1, (vert>>1)&1);
    float2 local = uv-.5;
    float2 size=s.mode>2.5?float2(.625,1.):float2(1.6);
    float2 p = a.position.xy+local*a.position.z*size;
    if(s.mode>2.5) uv=.5+local*size/((s.mode>3.5 && a.position.z<4.f)?1.52f:1.78f);
    float2 clip = p/float2(s.width,1080)*float2(2,-2)+float2(-1,1);
    float2 atlas = (float2(idx%16,idx/16)+uv)/float2(16,6);
    return {float4(clip,0,1),atlas,local,float4(a.ink.rgb*s.brightness,a.ink.a)};
}
fragment half4 letter(Pixel in [[stage_in]],texture2d<half> atlas [[texture(0)]],
                      constant Settings &s [[buffer(0)]]) {
    constexpr sampler linearSampler(filter::linear,mip_filter::linear,address::clamp_to_edge);
    half alpha=atlas.sample(linearSampler,in.uv).r;
    if(s.mode>3.5){
        // The CPU sends an ASCII index and a discrete two-ink recipe. Pack
        // the cell ground as RGB888, which fits exactly in a float.
        uint packed=uint(in.ink.a);
        float3 base=float3((packed>>16)&255,(packed>>8)&255,packed&255)/255.f;
        return half4(half3(mix(base*s.brightness,in.ink.rgb,float(alpha))),1);
    }
    if(s.mode>2.5){
        // Discrete pairs of pigment and paper. Each glyph occupies exactly
        // one fixed cell. The source print is never a background layer.
        constexpr float3 grounds[]={
            float3(240,220,182),float3(198,186,163),float3(137,135,124),
            float3(238,187,137),float3(255,250,231),float3(194,221,209),
            float3(125,177,185),float3(63,127,162),float3(25,87,139),float3(26,61,106),
            float3(55,87,115),float3(114,153,165),float3(244,220,171),float3(247,231,201),
            float3(250,238,213),float3(215,197,167)};
        float3 paper=grounds[uint(in.ink.a)]/255.;
        float3 ink=in.ink.rgb/s.brightness;
        float3 print=mix(paper,ink,float(alpha));
        return half4(half3(clamp(print*s.brightness,0.f,1.f)),1);
    }
    // The terminal uses neutral ink over warm paper. Earlier scenes use
    // additive light (zero source alpha with premultiplied colour).
    if(s.mode>1.5) return half4(half3(in.ink.rgb)*alpha,alpha);
    float falloff = max(0.f,1.f-dot(in.local,in.local)*4.f);
    half light = half(.059*falloff*falloff*in.ink.a);
    return half4(half3(in.ink.rgb)*(alpha+light),0);
}
