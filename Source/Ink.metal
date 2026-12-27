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
    if(s.mode>4.5)return half4(.44h,.58h,.65h,1);
    if(s.mode>3.5)return half4(.027h,.055h,.12h,1);
    if(s.mode>2.5)return half4(.945h,.875h,.737h,1);
    if(s.mode>1.5) {
        // Fixed paper colour and stationary shadow. No animated texture.
        float radius=s.spare>0?s.spare:min(193.f,s.width*.245f);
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
    if(s.mode>4.5){
        // Adjacent quads must derive a common edge from identical operands.
        // Adding two half pitches to separate centres can miss a pixel column.
        uint columns=uint(s.spare);
        float2 corner=float2(int(instance%columns)-int(columns/2),instance/columns)+uv;
        p=float2(s.width*.5f,0.f)+(corner-float2(.5f,0.f))*(a.position.z*size);
    }
    if(s.mode>2.5) uv=.5+local*size/((s.mode==4.f && a.position.z<s.spare*.75f)?1.52f:1.78f);
    float2 clip = p/float2(s.width,1080)*float2(2,-2)+float2(-1,1);
    float2 atlas = (float2(idx%16,idx/16)+uv)/float2(16,6);
    if(s.mode==2.f && idx==0)clip=float2(-2.f);
    return {float4(clip,0,1),atlas,local,float4(a.ink.rgb*s.brightness,a.ink.a)};
}
inline half4 paintLetter(float4 ink, half alpha, constant Settings &s) {
    // The CPU sends an ASCII index and a discrete two-ink recipe. Pack
    // the cell ground as RGB888, which fits exactly in a float.
    uint packed=uint(ink.a);
    float3 base=float3((packed>>16)&255,(packed>>8)&255,packed&255)/255.f;
    float3 c=mix(base*s.brightness,ink.rgb,float(alpha));
    if(s.mode>4.5){
        // Gentle shoulder on highlights. Keep the sun and the foam in gamut.
        float3 d=max(c-.84f,0.f);
        c=min(c,.84f)+d/(1.f+3.6f*d);
    }
    return half4(half3(c),1);
}

inline half4 waveInk(float4 pigment,half alpha,constant Settings &s){
        // Discrete pairs of pigment and paper. Each glyph occupies exactly
        // one fixed cell. The source print is never a background layer.
        constexpr float3 grounds[]={
            float3(240,220,182),float3(198,186,163),float3(137,135,124),
            float3(238,187,137),float3(255,250,231),float3(194,221,209),
            float3(125,177,185),float3(63,127,162),float3(25,87,139),float3(26,61,106),
            float3(55,87,115),float3(114,153,165),float3(244,220,171),float3(247,231,201),
            float3(250,238,213),float3(215,197,167)};
        float3 paper=grounds[uint(pigment.a)]/255.;
        float3 ink=pigment.rgb/s.brightness;
        float3 print=mix(paper,ink,float(alpha));
        return half4(half3(clamp(print*s.brightness,0.f,1.f)),1);
    }
struct Grid {
    uint columns, rows, windowX, windowY, windowW, windowH;
    float mip, detailMip, pitch;
};

// Each pixel in an opaque, regular painting has exactly one owner. Locate
// that cell and sample its character in a single full-screen triangle.
template<bool wave>
inline half4 drawGrid(Canvas in, texture2d<half> atlas, constant Settings &s,
                      device const Glyph *cells, constant Grid &grid) {
    float2 extent=float2(grid.columns,grid.rows);
    float2 v=(in.uv-.5f)*float2(s.width/(1080.f*.625f),1.f)*(wave?1080.f/grid.pitch:float(grid.rows))+extent*.5f;
    // Match the rasterizer's top-left ownership of shared edges, including
    // edges that snap to a pixel centre at 1/256 pixel coverage precision.
    float2 hit=v+float2(dfdx(v.x),dfdy(v.y))*(.5f/256.f);
    uint2 cell=uint2(clamp(hit,0.f,extent-1.f));
    uint index=cell.y*grid.columns+cell.x;
    uint2 offset=cell-uint2(grid.windowX,grid.windowY);
    bool fine=offset.x<grid.windowW && offset.y<grid.windowH;
    if(fine && !wave){
        // Each upper subrow appends only right halves, each lower one both.
        uint2 sub=uint2(clamp((hit-float2(cell))*2.f,0.f,1.f));
        uint row=grid.columns*grid.rows+offset.y*(3*grid.windowW);
        if(sub.y)index=row+grid.windowW+2*offset.x+sub.x;
        else if(sub.x)index=row+offset.x;
    }
    if(fine && wave){
        uint2 sub=uint2(clamp((hit-float2(cell))*2.f,0.f,1.f));
        uint n=2*sub.y+sub.x;
        index=n ? grid.columns*grid.rows+3*(offset.y*grid.windowW+offset.x)+n-1 : cell.y*grid.columns+cell.x;
    }
    Glyph a=cells[index];
    uint symbol=uint(a.position.w);
    float2 p=in.uv*float2(s.width,1080.f);
    float2 uv=.5f+(p-a.position.xy)/(a.position.z*(fine && !wave?1.52f:1.78f));
    float2 lookup=(float2(symbol%16,symbol/16)+uv)/float2(16,6);
    constexpr sampler linearSampler(filter::linear,mip_filter::linear,address::clamp_to_edge);
    half alpha=atlas.sample(linearSampler,lookup,level(fine?grid.detailMip:grid.mip)).r;
    if(wave)return waveInk(float4(a.ink.rgb*s.brightness,a.ink.a),alpha,s);
    return paintLetter(float4(a.ink.rgb*s.brightness,a.ink.a),alpha,s);
}

fragment half4 gridLetter(Canvas in [[stage_in]], texture2d<half> atlas [[texture(0)]],
                          constant Settings &s [[buffer(0)]], device const Glyph *cells [[buffer(1)]],
                          constant Grid &grid [[buffer(2)]]) {
    return drawGrid<false>(in,atlas,s,cells,grid);
}
fragment half4 waveLetter(Canvas in [[stage_in]], texture2d<half> atlas [[texture(0)]],
                          constant Settings &s [[buffer(0)]], device const Glyph *cells [[buffer(1)]],
                          constant Grid &grid [[buffer(2)]]) {
    return drawGrid<true>(in,atlas,s,cells,grid);
}

fragment half4 letter(Pixel in [[stage_in]],texture2d<half> atlas [[texture(0)]],
                      constant Settings &s [[buffer(0)]]) {
    constexpr sampler linearSampler(filter::linear,mip_filter::linear,address::clamp_to_edge);
    half alpha=atlas.sample(linearSampler,in.uv).r;
    if(s.mode>3.5)return paintLetter(in.ink,alpha,s);
    if(s.mode>2.5)return waveInk(in.ink,alpha,s);
    // The terminal uses neutral ink over warm paper. Earlier scenes use
    // additive light (zero source alpha with premultiplied colour).
    if(s.mode>1.5) return half4(half3(in.ink.rgb)*alpha,alpha);
    float falloff = max(0.f,1.f-dot(in.local,in.local)*4.f);
    half light = half(.059*falloff*falloff*in.ink.a);
    return half4(half3(in.ink.rgb)*(alpha+light),0);
}

// Shallow sheet in a staggered pool. State = surface, right/down flux, depth.
// Tracers = lifted fraction, suspended ink, aeration, available ink at lock.
// 240 x 135 at 192 Hz, spacing 3 canvas units. No simulation during normal writing.
kernel void floodStep(texture2d<float> state [[texture(0)]],
                      texture2d<float> tracer [[texture(1)]],
                      texture2d<float,access::write> next [[texture(2)]],
                      texture2d<float,access::write> dye [[texture(3)]],
                      texture2d<float> water [[texture(4)]],
                      device const ushort2 *stroke [[buffer(0)]],
                      constant float4 &args [[buffer(1)]],uint2 i [[thread_position_in_grid]]) {
    const uint2 sz=uint2(240,135);
    if(any(i>=sz))return;
    constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear);
    float2 uv=(float2(i)+.5f)/float2(sz);
    float2 p=uv*float2(720,405);
    if(args.x==0){
        float2 brush=(water.sample(s,uv,level(0)).rg*255-128)/float2(120,100);
        float a=args.z*6.2831853f*5/88;
        float y=p.y+18*sin(p.x*.012f+a)+6*sin(p.x*.025f-a);
        float2 ambient=float2(.026f*sin(y*.05f+p.x*.012f+2*a)+.026f*sin(y*.115f+p.x*.025f+3*a),
                              .036f*cos(.09f*p.x+.08f*y+4*a));
        float depth=1+.26f*sin(.0675f*p.x+.0285f*p.y)+.21f*sin(.0465f*p.y-.021f*p.x)+.125f*cos(.09f*p.y-.0575f*p.x);
        float ink=0;
        for(int k=0;k<9;k++){
            uint2 at=uint2((float2(i)+(float2(k%3,k/3)+.5f)/3)/float2(sz)*args.w*float2(1,round(args.w*.35f)/args.w));
            ushort2 m=stroke[at.y*uint(args.w)+at.x];
            ink+=float(m.x)/65535*smoothstep(-.012f,.063f,args.y-float(m.y)/600)/9;
        }
        float2 q=p-float2(709,395);
        float jet=exp(-dot(q*float2(.0004f,.00064f),q))*(1+.28f*sin(.12f*q.x-.066f*q.y)+.29f*cos(.067f*q.x+.09f*q.y));
        float2 v=ambient+float2(-.072f*brush.y,.073f*brush.x)-jet*float2(.42f,.33f);
        next.write(float4(.058f*brush.x+jet*.91f,v,depth),i);
        dye.write(float4(0,0,0,ink),i);return;
    }
    float2 dx=float2(1.f/240,0),dy=float2(0,1.f/135);
    float4 h=state.sample(s,uv,level(0)),r=state.sample(s,uv+dx,level(0)),b=state.sample(s,uv+dy,level(0));
    float4 l=state.sample(s,uv-dx,level(0)),u=state.sample(s,uv-dy,level(0));
    float4 fixedInk=tracer.sample(s,uv,level(0));
    constexpr float c=.362f;
    float2 v=h.yz;
    float2 prev=uv-v*c*float2(dx.x,dy.y);
    float2 adv=state.sample(s,prev,level(0)).yz;
    float2 grad=float2(r.x-h.x,b.x-h.x);
    float2 vel=mix(v,adv,.15f)-c*grad;
    float depth=h.w;
    float dR=(depth+r.w)*.5f,dB=(depth+b.w)*.5f,dL=(depth+l.w)*.5f,dU=(depth+u.w)*.5f;
    float div=dR*v.x+dB*v.y-dL*l.y-dU*u.z;
    float lap=dot(float4(dR,dB,dL,dU),float4(r.x,b.x,l.x,u.x)-h.x);
    float height=h.x-c*div+c*c*lap;
    height+=.019f*(r.x+l.x+u.x+b.x-4*h.x);
    vel+=.017f*(r.yz+l.yz+u.yz+b.yz-4*v);
    float2 land=min(p,float2(720,405)-p);
    float edge=1-smoothstep(0.f,22.f,min(land.x,land.y));
    if(args.x<96){
        float seconds=args.x/192;
        float2 axis=normalize(float2(.78f,.64f)),side=float2(-axis.y,axis.x);
        float2 d=float2(713,397)-p;
        float u0=dot(d,axis),y0=dot(d,side);
        float head=(u0-42-72*seconds-7*sin(y0*.095f+8*seconds))/13;
        float w=(y0+7*sin(18*seconds))/(40+45*seconds);
        float flux=.0185f*exp(-head*head-w*w)*smoothstep(.0f,.09f,seconds)*(1-smoothstep(.21f,.5f,seconds));
        flux*=1+.41f*sin(.19f*y0+seconds*11)+.40f*cos(.32f*y0-seconds*14);
        vel-=flux*(axis+side*(.32f*w+.21f*sin(.15f*y0+11*seconds)));
        height+=flux*.72f;
    }
    float speed=length(vel);
    float hit=smoothstep(.044f,.117f,max(0.f,h.x)*1.13f+speed*.46f);
    float ahead=args.x*(250.f/192.f)-length(float2(709,395)-p);
    hit*=smoothstep(-43.f,5.f,ahead);
    float lifted=min(1.f,fixedInk.r+hit*.156f);
    float released=fixedInk.a*(lifted-fixedInk.r);
    // Momentum loss at ink still adhering to the pool, then entrainment downstream.
    vel*=.9994f-.14f*edge-.18f*fixedInk.a*(1-fixedInk.r);
    height*=.99975f-.16f*edge;
    float2 drift=vel*2.6f+float2(-vel.y,vel.x)*clamp((r.z-l.z-b.y+u.y)*1.7f,-.7f,.7f);
    float4 upstream=tracer.sample(s,uv-drift*c*float2(dx.x,dy.y),level(0));
    float pigment=upstream.g*.987f+released*1.2f;
    float foam=upstream.b*.965f+hit*max(0.f,-div)*2.5f+.09f*released;
    next.write(float4(clamp(height,-1.f,1.f),clamp(vel,-1.f,1.f),depth),i);
    dye.write(float4(lifted,min(1.f,pigment),min(1.f,foam),fixedInk.a),i);
}

// Mid-Autumn: the writing and the displaced water share the playback clock.
// Evaluate the dynamics once per cell, keeping text anchored at every scale.
kernel void poolCells(texture2d<half,access::write> cells [[texture(0)]],
                      texture2d<float> water [[texture(1)]],
                      texture2d<float> surface [[texture(2)]],texture2d<float> tracers [[texture(3)]],
                      device const ushort2 *stroke [[buffer(0)]],
                      constant float4 &clock [[buffer(1)]],uint2 i [[thread_position_in_grid]]) {
    const uint w=cells.get_width(), h=cells.get_height();
    if(i.x>=w||i.y>=h)return;
    float2 cell=float2(i)+.5f,uv=cell/float2(w,h),p=uv*float2(720,405);
    float3 seed=fract(cell.xyx*.1031f);
    seed+=dot(seed,seed.yzx+33.33f);
    float t=clock.x, wash=clock.y;
    float r=fract((seed.x+seed.y)*seed.z),a=clock.z*(6.2831853f*5/88);
    float y=p.y+18*sin(p.x*.012f+a)+6*sin(p.x*.025f-a);
    float current=.5f+.21f*sin(y*.05f+p.x*.012f+a*2)+.14f*sin(y*.115f+p.x*.025f+a*3)+.12f*sin(.09f*p.x+.08f*y+4*a);
    constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear);
    float2 flow=water.sample(s,uv,level(0)).rg*255-128;
    float fade=1-smoothstep(0.f,.20f,wash);
    float wave=flow.x/120*fade;
    current+=flow.y*.0018f*fade;
    float b=clamp(.042f+(.085f+.075f*r)*current+.018f*r+wave*.37f,.016f,.69f);
    float id=clamp(floor(1.4f+8*current+5*r+wave*7),1.f,19.f);
    ushort2 m=stroke[i.y*w+i.x];
    float age=t-float(m.y)/600;
    float deposit=float(m.x)/65535*smoothstep(-.012f,.063f,age);
    if(wash>0){
        float4 pond=surface.sample(s,uv,level(0));
        float4 dye=tracers.sample(s,uv,level(0));
        float2 v=pond.yz;
        float2 grad=float2(surface.sample(s,uv+float2(1.f/240,0),level(0)).r,
                           surface.sample(s,uv+float2(0,1.f/135),level(0)).r)-pond.x;
        float tail=1-smoothstep(.80f,1.f,wash);
        float spray=dye.b*(.26f+1.07f*r);
        float slope=length(grad);
        float light=.75f*pond.x+.38f*length(v)+4.2f*dot(grad,float2(1,.72f))+slope*(1.6f+5.8f*r)+spray*.64f;
        float shine=.56f*tanh(light*(1.9f+2.8f*wash))*tail;
        b=clamp(b+shine,.013f,.88f);
        id=clamp(id+shine*24.f,1.f,23.f);
        deposit*=1-smoothstep(.04f,.94f,dye.r);
        deposit+=dye.g*tail*(.49f+.45f*r);
        deposit*=1-smoothstep(.80f,.97f,wash);
    }
    if(deposit>.002f){
        float v=pow(deposit,.48f),wet=exp(-max(age,0.f)*2.35f);
        b=mix(b,.82f+.16f*wet+.056f*r,v);
        id=mix(id,clamp(8+v*13+r*3+1.25f*wet,1.f,24.f),sqrt(v));
    }
    constexpr char ramp[]=" .,:;~-=+/|!rsvxcoa%#8WM@";
    cells.write(half4(half(ramp[uint(id+.5f)]-32)/255.h,half(b),half(deposit),1.h),i);
}
fragment half4 poolLetter(Canvas in [[stage_in]],constant Settings &s [[buffer(0)]],
                          texture2d<half> font [[texture(0)]],
                          texture2d<half,access::read> cells [[texture(1)]]) {
    float2 size=float2(cells.get_width(),cells.get_height());
    float2 uv=in.uv*size;
    half4 m=cells.read(uint2(uv));
    uint idx=uint(m.x*255.h+.5h);
    float2 pos=float2(idx%16,idx/16)+.5f+(fract(uv)-.5f)*float2(.38f,.615f);
    constexpr sampler sm(coord::normalized,filter::linear,mip_filter::linear);
    half mask=font.sample(sm,pos/float2(16,6),level(s.spare)).r;
    half3 fg=mix(half3(.94h,.914h,.85h),half3(1.h,.965h,.885h),m.b);
    return half4(mix(half3(34,33,31)/255.h,fg,mask*m.g)*half(s.brightness),1.h);
}

// RGB and the index in the same 95-character atlas are generated once per
// cell. Each screen fragment needs only one grid read and one font sample.
struct GlassParams {float mip,gain,quiet,wake,lift,aspect,monochrome,spring;};
fragment half4 aquariumLetter(Canvas in [[stage_in]], texture2d<half> atlas [[texture(0)]],
                             texture2d<half,access::read> field [[texture(1)]],
                             constant GlassParams& g [[buffer(0)]]) {
    constexpr sampler s(coord::normalized,filter::linear,mip_filter::linear);
    const float2 size=float2(field.get_width(),field.get_height());
    // Keep the full tank visible on laptop panels. On panoramic and tall
    // screens taper the margin instead of stretching a fish indefinitely.
    float2 stretch=max(float2(1),float2(g.aspect/1.96f,1.50f/g.aspect));
    float2 uv=(in.uv-.5f)*stretch+.5f;
    // Do not replicate one edge texel across an entire side panel.
    if(any(uv<0.f)||any(uv>=1.f))return half4(.024h,.033h,.042h,1.h);
    float2 pos=clamp(uv*size,float2(.001f),size-.001f);
    half4 card=field.read(uint2(pos));
    uint k=min(94u,uint(card.r*255.h+.5h));
    float2 cell=(float2(k%16,k/16)+.5f+(fract(pos)-.5f)*float2(.38f,.61f))/float2(16,6);
    half glyph=atlas.sample(s,cell,level(g.mip)).r;
    half3 rgb=card.gba;
    float edge=max(stretch.x>1.f?abs(uv.x-.5f):0.f,stretch.y>1.f?abs(uv.y-.5f):0.f);
    half veil=half(1.-.85f*smoothstep(.476f,.50f,edge));
    float clock=1.-smoothstep(.02f,.36f,abs(in.uv.x-.5f));
    float ends=1.-smoothstep(.08f,.40f,min(in.uv.y,1.-in.uv.y));
    half gain=half(g.gain*(1.-g.quiet*(.09f+.37f*clock*ends)+.07f*g.lift+.09f*g.wake));
    if(g.monochrome>.5f){
        constexpr half3 silver[]={{.835h,.965h,1.036h},{.978h,1.h,1.013h},{.839h,.985h,.905h},
                                  {1.h,.91h,.794h},{1.035h,1.02h,.885h}};
        half3 tint=silver[min(4u,uint(card.a*255.h+.5h))];
        return half4(tint*mix(card.g,card.b,glyph)*gain*veil,1.h);
    }
    half y=dot(rgb,half3(.213h,.715h,.072h));
    half3 pigment=clamp(rgb+(rgb-half3(y))*.22h,half3(0),half3(1));
    // Bright reflections on water and pale sand need some space
    // between the darkest part of a cell and the white stroke within it.
    half ground=.456h+.102h*y;
    if(g.spring>.5f)ground=.481h+.132h*y+.214h*y*y;
    half3 paper=pigment*ground;
    half3 pen=min(half3(1),pigment*2.005h+.033h);
    return half4(mix(paper,pen,glyph)*gain*veil,1.h);
}
