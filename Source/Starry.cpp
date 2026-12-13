#include "Starry.hpp"
#include "Mode.h"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace {
using P=simd_float2;
using RGB=simd_float3;
constexpr float tau=6.28318530718f;
// Preserve the original plate coordinate system for every existing landmark.
// The outpaint adds 240 logical samples on either side, including overscan.
constexpr int W=960,H=766,pad=240,stride=W+2*pad;
constexpr float west=-232,east=1192;
constexpr float left=32,right=930,top=21,bottom=742;
constexpr float cx=(left+right)/2,cy=(top+bottom)/2;
float unit(float t){ return std::clamp(t,0.f,1.f); }
float lerp(float a,float b,float t){ return a+(b-a)*t; }
float ease(float a,float b,float x){ float s=unit((x-a)/(b-a)); return s*s*(3-2*s); }
float sq(float x){ return x*x; }
float noise(unsigned x){
    x^=x>>16; x*=0x7feb352d; x^=x>>15; x*=0x846ca68b; x^=x>>16;
    return (x>>8)*(1.f/16777216.f)-.5f;
}
float light(RGB v){return simd_dot(v,RGB{.255f,.63f,.115f});}
RGB color(unsigned c){return RGB{float(c>>16),float((c>>8)&255),float(c&255)};}
unsigned pack(RGB c){return (unsigned(c.x)<<16)|(unsigned(c.y)<<8)|unsigned(c.z);}

// Ultramarine, blue-green, lamps and stars, bark, and the pale horizon.
// Every step on a ramp changes the printable character as well as its tone.
enum { Blue, Teal, Gold, Bark, Mist, Halo, Ramps };
constexpr unsigned steps[][7]={
    {0x02071b,0x0a1e51,0x144489,0x2e75bd,0x6aa8dc,0xb4daee,0xfffce1},
    {0x040e1c,0x0b2b4a,0x0f516e,0x2989a2,0x69b7c6,0xb5e1df,0xfffbd6},
    {0x191125,0x603528,0xb66321,0xe58811,0xffb414,0xffdc42,0xfff59c},
    {0x030613,0x181520,0x392931,0x72503f,0xb88b53,0xe1bd86,0xffeeae},
    {0x071231,0x163853,0x355974,0x66949c,0x95beb0,0xd7e5bf,0xfffbd8},
    {0x0e1b35,0x254251,0x516c72,0x87986e,0xbdca7c,0xece6a0,0xfff9cf}
};
constexpr int levels=32;
constexpr bool unique(const char *s,int n){
    for(int i=0;i<n;++i){
        if(s[i]<'!' || s[i]>'~')return false;
        for(int j=0;j<i;++j)if(s[i]==s[j])return false;
    }
    return true;
}
struct Ink {simd_float4 rgba; float glyph;};
struct Palette {
    Ink data[Ramps][4][levels];
    Palette(){
        constexpr const char *letters[]={
            ".,:`'^~_-=*+!;rsvcoxaunmwh8%#&@$",
            ".,:`'~-_!(/+7?rvscotxkynmA4%#&@$",
            ".,:`'~-=!\\)+7?rvscotxkynmA4%#&@$",
            ".,:`'^~|!il+;frsIcotxHynmM8%#&@$"};
        static_assert(unique(letters[0],levels) && unique(letters[1],levels) &&
                      unique(letters[2],levels) && unique(letters[3],levels));
        for(int r=0;r<Ramps;++r)for(int d=0;d<4;++d)for(int i=0;i<levels;++i){
            auto pigment=[&](float t){
                t=unit(t)*6; int k=std::min(5,int(t));
                RGB a=color(steps[r][k]),b=color(steps[r][k+1]);
                return a+(b-a)*(t-k);
            };
            float t=float(i)/(levels-1);
            if(r==Blue || r==Teal)t+=.085f*sinf(t*3.14159f);
            if(r==Bark)t+=.13f*sinf(t*3.14159f);
            RGB ground=pigment(t*.85f-.025f);
            RGB ink=pigment(t+.215f+.075f*sinf(t*3.14159f));
            if(t>.77f) ink+= (RGB{255,255,231}-ink)*((t-.77f)*2);
            data[r][d][i]={{ink.x/255,ink.y/255,ink.z/255,float(pack(ground))},float(letters[d][i]-32)};
        }
    }
};
const Palette inks;
void set(Glyph &g,int r,int d,float value){
    const Ink &i=inks.data[r][d][std::clamp(int(value*(levels-1)+.5f),0,levels-1)];
    g.position.w=i.glyph; g.ink=i.rgba;
}

struct Star {float x,y,r;};
constexpr Star stars[]={{116,53,40},{231,45,22},{337,49,33},{400,68,24},{582,83,45},
    {237,148,34},{670,189,44},{320,260,26},{59,352,21},{141,369,30},{348,406,63},{852,144,106}};
constexpr P windows[]={{469,644},{652,643},{703,619},{729,654},{752,652},{776,680},{562,694},{580,694}};
struct Tip {float x,y,base,amplitude,lag;};
constexpr Tip tipsOfTree[]={{198,58,206,4.6f,0},{157,247,341,2.7f,.63f},{185,237,319,2.2f,.98f},{291,438,500,1.9f,1.32f}};

float horizon(float x){
    constexpr P ridge[]={{-244,451},{-202,439},{-163,456},{-104,441},{-61,445},
        {-10,472},{30,485},{68,511},{102,524},{153,548},{336,561},{417,519},{469,540},
        {521,520},{573,489},{642,473},{695,495},{753,469},{828,454},{855,419},{907,386},{937,392},{967,400},{992,394},{1009,379},{1041,380},
        {1083,366},{1125,359},{1143,330},{1203,321}};
    for(unsigned i=1;i<std::size(ridge);++i) if(x<=ridge[i].x){
        auto a=ridge[i-1],b=ridge[i];
        return lerp(a.y,b.y,unit((x-a.x)/(b.x-a.x)));
    }
    return ridge[std::size(ridge)-1].y;
}
float cypress(float x,float y){
    constexpr RGB tree[]={{52,198,198},{89,185,208},{158,182,202},{202,191,216},{246,179,227},
        {292,155,228},{346,164,242},{409,151,249},{446,149,261},{480,147,305},{555,139,366},{600,130,380}};
    if(y<52)return 0;
    for(unsigned i=1;i<std::size(tree);++i) if(y<=tree[i].x){
        RGB a=tree[i-1],b=tree[i];float t=(y-a.x)/(b.x-a.x);
        return ease(-4,3,std::min(lerp(a.z,b.z,t)-x,x-lerp(a.y,b.y,t)));
    }
    return 0;
}

// Brush runs in 960 x 766 plate coordinates. Directions are oriented, so
// the two sides of a curl never slide together as in a simple pan.
struct Run {float spread,speed; std::initializer_list<P> path;};
const Run runs[]={
    // These paths follow the outpaint across both old edges (32 and 930).
    {36,.72,{{-244,56},{-183,84},{-85,98},{-20,78},{0,86},{35,116},{90,160}}},
    {38,1.1,{{-244,134},{-198,142},{-151,174},{-105,175},{-39,143},{-7,143},{21,168},{51,201},{85,204},{144,222},{220,207},{286,180},{353,139},{414,130},{483,142},{544,162},{587,205},{604,243},{598,278},{571,301}}},
    {31,1.2,{{-244,155},{-191,183},{-145,202},{-88,209},{-34,188},{-3,184},{33,216},{82,263},{151,274},{223,258},{296,217},{355,181},{425,156},{486,164},{530,190},{559,231},{560,268},{542,295},{517,300},{497,292}}},
    {26,1.05,{{258,290},{294,258},{341,224},{390,191},{443,186},{482,200},{509,228},{515,254},{505,272},{491,277},{482,263},{488,252}}},
    {24,.99,{{570,304},{540,319},{508,318},{473,303},{458,266},{445,238},{425,224},{401,231},{385,264},{389,307},{414,336},{461,354},{503,355}}},
    {25,.90,{{382,232},{364,263},{365,304},{384,347},{420,378},{466,391},{529,381},{567,357}}},
    {28,.96,{{593,319},{553,340},{517,352},{483,350},{444,334},{426,297},{421,265},{430,250}}},
    {26,1.02,{{531,403},{580,370},{612,333},{645,321},{670,341},{672,366},{660,384},{636,386},{624,372},{631,359},{642,357}}},
    {24,1.05,{{638,346},{616,358},{614,385},{636,403},{672,409},{703,394},{720,362},{714,330},{690,303},{651,292},{615,301},{569,326},{530,341}}},
    {32,.86,{{236,356},{286,321},{328,295},{350,259},{380,218}}},
    {43,.55,{{-244,5},{-160,36},{-102,48},{-22,30},{120,72},{294,98},{402,108},{485,82},{546,35},{665,-4}}},
    {49,.54,{{573,153},{606,192},{625,246},{679,267},{742,290},{800,289},{905,260},{970,255},{1021,233},{1078,188},{1139,148},{1203,130}}},
    {43,.70,{{-244,338},{-176,333},{-105,306},{-51,299},{-15,311},{30,354},{69,398},{117,417},{157,453},{217,483},{280,485},{355,472},{439,459},{517,447},{607,432},{704,428},{769,398},{838,343},{880,323},{935,298},{981,286},{1021,280},{1062,263},{1101,225},{1146,183},{1204,157}}},
    {34,.66,{{-244,433},{-171,415},{-126,391},{-64,380},{-13,401},{37,446},{91,457},{104,486},{148,520},{227,532},{300,514},{387,492},{478,481},{550,463},{626,449},{702,440},{768,419},{828,376},{910,337},{951,329},{1000,316},{1037,324},{1065,316},{1107,293},{1170,234},{1203,216}}},
    {39,.46,{{-244,180},{-138,232},{-93,234},{-48,232},{-4,258},{34,292},{99,311},{170,305},{229,285},{269,254}}},
    {38,.40,{{725,11},{700,54},{705,105},{722,159},{764,206},{806,236},{861,242},{926,238},{969,216},{1003,173},{1037,118},{1067,91},{1098,71},{1163,37}}}
};
struct Guide {P direction; float strength;};
Guide guide(P p){
    P v={0,0}; float sum=0, strongest=0;
    for(const Run &line:runs){
        auto i=line.path.begin(); P a=*i++,nearest={0,0}; float best=1;
        for(;i!=line.path.end();++i){
            P b=*i,d=b-a; float len2=simd_length_squared(d);
            P dif=p-a-d*unit(simd_dot(p-a,d)/len2);
            float dist=simd_length_squared(dif)/sq(line.spread*1.65f);
            if(dist<best){best=dist;nearest=d/sqrtf(len2);}
            a=b;
        }
        float w=sq(1-best); v+=nearest*(line.speed*w); sum+=w;
        strongest=std::max(strongest,w);
    }
    v=(v+P{.024f,0})/(sum+.06f);
    for(auto a:stars){
        P d=p-P{a.x,a.y}; float r=simd_length(d);
        if(r>1.5f*a.r) continue;
        float w=ease(1.50f,.76f,r/a.r);
        P orbit=P{-d.y,d.x}*(.55f/std::max(.42f*a.r,r));
        v+=(orbit-v)*w; strongest=std::max(strongest,w);
    }
    float sky=ease(horizon(p.x),horizon(p.x)-13,p.y)*(1-cypress(p.x,p.y));
    return {v*sky,(.36f+.64f*strongest)*sky};
}
int ramp(RGB c,float x,float y){
    // Separate the orange crescent from its much paler lemon aureole.
    if(x>738 && x<971 && y<260 && c.x>c.z+.04f) {
        if(c.x>c.y+.115f && sq((x-855)/57)+sq((y-147)/58)<1.07f)return Gold;
        return Halo;
    }
    if(c.x>c.z+.068f && c.y>c.z+.025f && c.x>.35f){
        if(y>585 && c.x>c.z+.13f && c.y>.31f)return Gold;
        for(auto s:stars)if(sq(x-s.x)+sq(y-s.y)<sq(s.r*1.12f))
            return (c.x>c.z+.20f || c.x>c.y+.055f)?Gold:Halo;
        if(y<530 && c.y>c.x-.05f)return Mist;
    }
    if(c.x>c.z-.025f && x>112 && x<460 && y>48 && (c.y<.38f || y>548 || cypress(x,y)>.15f))return Bark;
    if(c.y>c.z-.042f && c.x>c.z-.086f && c.y>.51f)return Mist;
    if(c.y>c.z*.87f && c.z>c.x+.055f)return Teal;
    return Blue;
}
int orientation(P v){
    if(fabsf(v.x)>2*fabsf(v.y))return 0;
    if(fabsf(v.y)>2*fabsf(v.x))return 3;
    return v.x*v.y<0?1:2;
}
}

bool Starry::load(){
    if(!scan.empty())return true;
    if(source.empty())return false;
    using Pixel=simd_uchar4;
    auto read=[](const std::string &name,int w,int h,std::vector<Pixel> &pixels){
        auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)name.data(),name.size(),false);
        if(!url)return false;
        auto file=CGImageSourceCreateWithURL(url,nullptr);CFRelease(url);
        if(!file)return false;
        auto image=CGImageSourceCreateImageAtIndex(file,0,nullptr);CFRelease(file);
        if(!image)return false;
        pixels.resize(w*h);
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(pixels.data(),w,h,8,w*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(space);
        if(!ctx){CGImageRelease(image);return false;}
        CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
        CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
        CGContextRelease(ctx);CGImageRelease(image);
        return true;
    };
    constexpr int wideW=1774,wideH=887;
    std::vector<Pixel> original,wide;
    auto dir=std::filesystem::path(source).parent_path();
    if(!read(source,W,H,original) || !read((dir/"StarryWide.png").string(),wideW,wideH,wide))return false;

    // The outpaint reinterpreted the middle. Sample only its two wings.
    // Offsets in PNG pixels measured on matching patches at each height
    // register the incoming blue strokes, the ridges and the village separately.
    struct Tie { float row; P l,r; };
    constexpr Tie ties[]={
        {0,{-5,2},{-5,3}}, {145,{-2,3},{-6,3}}, {265,{0,3},{-6,3}},
        {377,{1,1},{-7,3}}, {473,{3,-2},{-7,1}}, {525,{4,-4},{-6,-1}},
        {600,{11,-9},{-6,-2}}, {666,{2,-7},{-8,-2}}, {766,{2,-5},{-7,-5}}};
    scan.resize(stride*H);
    for(int j=0;j<H;++j){
        int b=1;
        while(ties[b].row<j)++b;
        auto lo=ties[b-1],hi=ties[b];
        float f=(j-lo.row)/(hi.row-lo.row);
        for(int i=0;i<stride;++i){
            int x=i-pad;
            float inset=std::min(x-left,right-x);
            auto &out=scan[j*stride+i];
            if(inset>=36){out=original[j*W+x];continue;}
            P bias=x<cx ? lo.l+(hi.l-lo.l)*f : lo.r+(hi.r-lo.r)*f;
            float u=std::clamp(300+1.23f*x+bias.x,0.f,float(wideW-2));
            float v=std::clamp(-15+1.22f*j+bias.y,0.f,float(wideH-2));
            int k=int(v)*wideW+int(u);
            u-=int(u);v-=int(v);
            auto linear=[&](int n){
                auto a=wide[n],b=wide[n+1];
                return RGB{float(a.x),float(a.y),float(a.z)}*(1-u)+RGB{float(b.x),float(b.y),float(b.z)}*u;
            };
            RGB c=linear(k)*(1-v)+linear(k+wideW)*v;
            // The generated ridges have slightly higher contrast than the
            // scan. Match their value range before sampling the shared grid.
            c=c*.91f+RGB{9,11,12};
            if(inset>0){
                auto a=original[j*W+x];
                c+=(RGB{float(a.x),float(a.y),float(a.z)}-c)*ease(0,36,inset);
            }
            out=Pixel{uint8_t(c.x+.5f),uint8_t(c.y+.5f),uint8_t(c.z+.5f),255};
        }
    }
    return true;
}

RGB Starry::paint(float x,float y) const {
    x=std::clamp(x,west,east); y=std::clamp(y,top,bottom);
    int i=int(floorf(x)),j=int(y);
    auto at=[&](int k){auto c=scan[k];return RGB{float(c.x),float(c.y),float(c.z)};};
    int k=j*stride+i+pad; float u=x-i,v=y-j;
    return ((at(k)*(1-u)+at(k+1)*u)*(1-v)+(at(k+stride)*(1-u)+at(k+stride+1)*u)*v)*(1.f/255);
}

// Estimate the axis of the local brush marks from the structure tensor.
// A guide disambiguates the two possible directions along that axis.
void Starry::project(float span){
    width=span; frame.clear(); threads.clear(); tips.clear(); lamps.clear();
    constexpr int step=4,nx=stride/step,ny=H/step;
    std::vector<Guide> field(nx*ny);
    for(int j=0;j<ny;++j)for(int i=0;i<nx;++i){
        float x=i*step-pad,y=j*step; auto f=guide(P{x,y});
        if(f.strength>0){
            float xx=0,xy=0,yy=0;
            for(int u=-5;u<=5;u+=2)for(int v=-5;v<=5;v+=2){
                float h=light(paint(x+u+1,y+v)-paint(x+u-1,y+v));
                float k=light(paint(x+u,y+v+1)-paint(x+u,y+v-1));
                xx+=h*h; xy+=h*k; yy+=k*k;
            }
            float angle=.5f*atan2f(-2*xy,yy-xx);
            P axis={cosf(angle),sinf(angle)};
            float align=simd_dot(axis,f.direction);
            float coherence=sqrtf(sq(xx-yy)+4*xy*xy)/(xx+yy+.004f);
            f.direction+=(axis*align-f.direction)*(.83f*coherence);
        }
        field[j*nx+i]=f;
    }
    auto flow=[&](P p){
        float x=std::clamp(p.x,west,east)/step,y=std::clamp(p.y,top,bottom)/step;
        int i=int(floorf(x)),j=int(y);float u=x-i,v=y-j;
        const Guide *a=&field[j*nx+i+pad/step];
        return Guide{(a->direction*(1-u)+a[1].direction*u)*(1-v)+
            (a[nx].direction*(1-u)+a[nx+1].direction*u)*v,
            lerp(lerp(a->strength,a[1].strength,u),lerp(a[nx].strength,a[nx+1].strength,u),v)};
    };
    auto average=[&](float x,float y){
        return (paint(x,y)*2+paint(x-1,y-.95f)+paint(x+1,y+.95f)+paint(x,y-1.55f)+paint(x,y+1.55f))*(1.f/6);
    };
    // Trace through one continuous pigment and direction field across both
    // joins. Keep the full height of the painting on narrow displays.
    auto pigment=[&](float x,float y){
        if(y<top || y>bottom)return average(x,y)*ease(102,0,std::max(top-y,y-bottom));
        return average(x,y);
    };
    constexpr float pitch=1080.f/202,cell=pitch*.625f;
    float scale=std::min(1080/(bottom-top),span/(right-left));
    int cols=int(ceilf(span/cell)); if(!(cols&1))++cols;
    frame.reserve(cols*202); threads.reserve(cols*139);
    for(int j=0;j<202;++j)for(int i=0;i<cols;++i){
        unsigned n=unsigned(frame.size());
        float sx=span*.5f+(i-cols/2)*cell,sy=(j+.5f)*pitch;
        float x=cx+(sx-span*.5f)/scale,y=cy+(sy-540)/scale;
        // Only beyond the outpaint's 2:1 bleed, spread the extra landscape
        // across ultrawide displays without stretching the original.
        const float extra=span*.5f/scale-(right-left)*.5f;
        if(extra>259) {
            float offset=std::max(left-x,x-right);
            if(offset>0){
                float f=offset/extra;
                float mapped=offset/(1+(extra/259-1)*f);
                x=x<cx?left-mapped:right+mapped;
            }
        }
        RGB c=pigment(x,y);
        float L=light(c),fuzz=.023f*noise(n);
        int r=ramp(c,x,y);
        auto wind=flow(P{x,y});
        int d=orientation(wind.direction);
        frame.push_back({{sx,sy,pitch,0},{}});
        auto &g=frame.back();
        set(g,r,d,L+fuzz);
        if(y<top || y>bottom)continue;
        bool detail=false;
        for(int k=0;k<int(std::size(tipsOfTree));++k){
            auto t=tipsOfTree[k];
            float mid=t.x+(k==0?-5*sinf((y-t.y)*.025f):.036f*(y-t.y));
            float w=ease(24,13,fabsf(x-mid))*ease(t.base,t.y,y)*ease(t.y-11,t.y,y);
            if(w<=0)continue;
            tips.push_back({n,x,y,w*t.amplitude,t.lag,k});detail=true;break;
        }
        if(detail)continue;
        if(y>590 && c.x>c.z+.08f && c.x>.35f && c.y>.24f){
            for(int k=0;k<int(std::size(windows));++k){
                auto p=windows[k];
                if(fabsf(p.x-x)>8 || fabsf(p.y-y)>9)continue;
                lamps.push_back({n,x,y,std::clamp(L+.12f,.41f,.89f),k*2.39996f+.32f*noise(n),k});
                break;
            }
        }
        if(y>570 || wind.strength<.008f || (x>530 && x<551 && y>472) || r==Bark)continue;
        float accent=0,phase=0;
        int rate=(x>380 && y>143 && y<415)?9:7;
        for(int k=0;k<int(std::size(stars));++k){
            auto a=stars[k]; float dx=x-a.x,dy=y-a.y,dist=hypotf(dx,dy)/a.r;
            if(dist>1.30f)continue;
            float ring=ease(1.3f,.74f,dist);
            bool moon=k==int(std::size(stars))-1;
            wind.strength*=lerp(1,moon?.60f:.72f,ring)*ease(moon?.53f:.04f,moon?.70f:.35f,dist);
            accent=ring*ease(.05f,.35f,dist)*.068f;
            phase=atan2f(dy,dx)*3-8*dist+k*2.39996f;
            rate=4+k%3;
            break;
        }
        if(wind.strength<.008f)continue;
        Thread a={n,uint8_t(r),uint8_t(d),uint8_t(rate),wind.strength,accent,phase,{}};
        a.path[reach]=uint8_t(unit(L+fuzz)*255+.5f);
        // Trace in both directions once. Midpoint integration follows the
        // bend of the local brushwork even around a tight eye.
        for(int sign:{-1,1}){
            P p={x,y};
            for(int q=1;q<=reach;++q){
                float ds=sign*3.55f;
                P v=flow(p).direction;
                P mid=p+v*(ds*.5f);
                p+=flow(mid).direction*ds;
                RGB rgb=pigment(p.x,p.y);
                float lum=light(rgb);
                a.path[reach+q*sign]=uint8_t(unit(lum+fuzz)*255+.5f);
            }
        }
        threads.push_back(a);
    }
}

void Starry::expose(float phase){
    // Crossfade two successive passages through each streamline. The sample
    // moves in one direction across the seam and through the reference pose.
    struct Slice {int i; float fraction,blend;};
    Slice slice[10];
    for(int k=4;k<=9;++k){
        float t=phase*k; t-=floorf(t); float x=reach*(1-t);
        int i=std::min(int(x),reach-1);
        slice[k]={i,x-i,t*t*(3-2*t)};
    }
    float q=phase*tau;
    for(auto &a:threads){
        const auto &s=slice[a.rate];
        auto sample=[&](int i){return lerp(a.path[i],a.path[i+1],s.fraction);};
        float base=a.path[reach];
        float value=lerp(sample(s.i),sample(s.i+reach),s.blend);
        // Recover some of the local contrast lost at the middle of a dissolve.
        value+=(value-base)*(.22f*s.blend*(1-s.blend));
        float t=lerp(base,value,.88f*a.weight)*(1.f/255);
        if(a.accent>0)t+=a.accent*(sinf(a.phase-(a.rate-1)*q)-sinf(a.phase))*sinf(.5f*q)*sinf(.5f*q);
        set(frame[a.index],a.ramp,a.direction,t);
    }
    for(auto &a:tips){
        float lag=a.phase+.007f*(a.y-tipsOfTree[a.group].y);
        float gust=.75f*(sinf(2*q-lag)+sinf(lag)*cosf(q))+.25f*sinf(5*q)*cosf(q+lag);
        float x=a.x-a.strength*gust,y=a.y;
        RGB c=(paint(x,y)*2+paint(x-1,y-.95f)+paint(x+1,y+.95f)+paint(x,y-1.55f)+paint(x,y+1.55f))*(1.f/6);
        // A tip can cross several pigments at the same brightness. Give
        // every (pigment, value) pair a unique ASCII symbol in this region.
        constexpr char tipInk[]=".,:'`^\"~-_;|!/+()[]{}<>\\=irltfjvxsczunaoehkbywgdpq"
                                "0123456789ILJTFYVXKCSUZANOEHBRQGPDW%*&#M@$?";
        constexpr int grades=15;
        static_assert(unique(tipInk,grades*Ramps));
        int level=int(unit(light(c)+.023f*noise(a.index))*(grades-1)+.5f);
        int hue=ramp(c,x,y);
        auto &cell=frame[a.index];
        set(cell,hue,3,float(level)/(grades-1));
        cell.position.w=tipInk[level*Ramps+hue]-32;
    }
    for(auto &a:lamps){
        float f=a.phase;
        float glow=.039f*(sinf((2+a.group%3)*q+f)-sinf(f))+.018f*(sinf((7+a.group%5)*q-f)+sinf(f));
        set(frame[a.index],Gold,0,a.strength+glow);
    }
}
const std::vector<Glyph>& Starry::draw(float span,double seconds){
    if(!load())return frame;
    if(span!=width)project(span);
    double phase=std::remainder(seconds-waveKeySecond,wavePeriod)/wavePeriod;
    expose(fabs(phase)<1e-7?0:float(phase));
    return frame;
}
