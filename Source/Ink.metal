#include <metal_stdlib>
using namespace metal;
struct Glyph { float4 position; float4 ink; };
struct Settings { float width; float mode; float brightness; float spare; };
struct Pixel {
    float4 position [[position]];
    float2 uv;
    float2 local;
    float4 ink;
};
struct Canvas { float4 position [[position]]; float2 uv; };

vertex Canvas background(uint i [[vertex_id]]) {
    float2 p = float2(i==1 ? 2 : 0, i==2 ? 2 : 0);
    return {float4(p*float2(2,-2)+float2(-1,1),0,1),p};
}
fragment half4 wash(Canvas in [[stage_in]], constant Settings &s [[buffer(0)]]) {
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
    float2 p = a.position.xy+local*a.position.z*1.6;
    float2 clip = p/float2(s.width,1080)*float2(2,-2)+float2(-1,1);
    float2 atlas = (float2(idx%16,idx/16)+uv)/float2(16,6);
    return {float4(clip,0,1),atlas,local,float4(a.ink.rgb*s.brightness,a.ink.a)};
}
fragment half4 letter(Pixel in [[stage_in]],texture2d<half> atlas [[texture(0)]],
                      constant Settings &s [[buffer(0)]]) {
    constexpr sampler linearSampler(filter::linear,mip_filter::linear,address::clamp_to_edge);
    half alpha=atlas.sample(linearSampler,in.uv).r;
    // The terminal uses neutral ink over warm paper. Earlier scenes use
    // additive light (zero source alpha with premultiplied colour).
    if(s.mode>1.5) return half4(half3(in.ink.rgb)*alpha,alpha);
    float falloff = max(0.f,1.f-dot(in.local,in.local)*4.f);
    half light = half(.059*falloff*falloff*in.ink.a);
    return half4(half3(in.ink.rgb)*(alpha+light),0);
}
