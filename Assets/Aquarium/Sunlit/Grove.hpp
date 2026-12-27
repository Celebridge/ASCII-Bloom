#pragma once

#include "Aquarium/Tank.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace springgrove {
namespace detail {

struct Pigment {
    float r, g, b;

    Pigment operator+(Pigment p) const { return {r+p.r,g+p.g,b+p.b}; }
    Pigment operator*(float k) const { return {r*k,g*k,b*k}; }
};

inline float clip(float x) { return std::clamp(x,0.f,1.f); }
inline float blend(float a,float b,float t) { return a+(b-a)*t; }
inline Pigment blend(Pigment a,Pigment b,float t) { return a*(1-t)+b*t; }
inline float smooth(float a,float b,float x) {
    const float t=clip((x-a)/(b-a));
    return t*t*(3-2*t);
}

inline uint32_t hash(uint32_t n) {
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return n^(n>>16);
}

inline float grain(uint32_t n) { return (hash(n)>>8)*(1.f/16777216.f); }

struct Seeds {
    uint32_t next;
    float unit() { return grain(next++); }
    float between(float a,float b) { return blend(a,b,unit()); }
    int count(int a,int b) { return a+int(unit()*(b-a+1)); }
};

inline float noise(float x,float y,uint32_t seed) {
    const int i=int(std::floor(x)),j=int(std::floor(y));
    const float u=smooth(0,1,x-i),v=smooth(0,1,y-j);
    const uint32_t key=uint32_t(i)*832381u+uint32_t(j)*65891u+seed;
    return blend(blend(grain(key),grain(key+832381u),u),
                 blend(grain(key+65891u),grain(key+898272u),u),v);
}

inline float stoneNoise(float x,float y,uint32_t seed) {
    return .58f*noise(x,y,seed)+.28f*noise(2.17f*x,2.03f*y,seed+4693)
        +.14f*noise(4.79f*x,4.12f*y,seed+6929);
}

inline uint8_t byte(float a) { return uint8_t(std::lround(std::clamp(a,0.f,255.f))); }
inline uint8_t mark(char c) { return uint8_t(c-32); }
inline char strokeMark(float x,float y) {
    const float side=std::abs(x),rise=std::abs(y);
    if(side>2.05f*rise)return '-';
    if(side<.48f*rise)return '|';
    return x*y>0?'\\':'/';
}

inline float floorEdge(float x) {
    return .584f+.023f*std::sin(x*8.7f+.57f)+.012f*std::sin(x*20.f-1.7f);
}
inline float groundDepth(float y) {
    return -1.05f+1.55f*std::pow(clip((y-.567f)/.433f),1.13f);
}

struct Canvas {
    int width,height;
    aquarium::Site* sites;

    float x(int i) const { return (i+.5f)/width; }
    float y(int j) const { return (j+.5f)/height; }
    int col(float x) const { return std::clamp(int(std::floor(x*width)),0,width); }
    int row(float y) const { return std::clamp(int(std::floor(y*height)),0,height); }

    void put(int i,int j,Pigment ink,char letter,int depth,uint8_t tag,float cover=1.f) {
        auto& cell=sites[j*width+i];
        if(depth<cell.depth||cover<=.025f)return;
        if(cover<.998f)ink=blend({float(cell.r),float(cell.g),float(cell.b)},ink,cover);
        cell.r=byte(ink.r);
        cell.g=byte(ink.g);
        cell.b=byte(ink.b);
        if(cover>.41f)cell.glyph=mark(letter);
        if(cover>.50f){cell.depth=int8_t(depth);cell.tag=tag;}
    }
};

inline void riverbed(Canvas& canvas) {
    for(int j=0;j<canvas.height;++j)for(int i=0;i<canvas.width;++i){
        const float x=canvas.x(i),y=canvas.y(j);
        const uint32_t k=uint32_t(i)*1640531513u+uint32_t(j)*2246822519u;
        const float fleck=grain(k);
        const float ripples=noise(12*x+3*y,18*y,1907);
        const float clearness=smooth(.03f,.77f,y);
        const float skylight=std::exp(-4.9f*std::pow(x-.45f+.10f*y,2.f));
        const float cool=smooth(.46f,.96f,x)*smooth(.68f,.13f,y);
        const float edge=.86f+.14f*skylight;
        const float upper=smooth(.26f,.015f,y);
        const float haze=smooth(.36f,.64f,y)*noise(11.4f*x+2*y,9*y,7059);
        Pigment water=blend({92,204,220},{56,158,142},clearness);
        water=blend(water,{55,171,201},.36f*cool);
        water=water*edge+Pigment{26,31,21}*(upper*skylight)
            +Pigment{6,10,8}*(ripples-.5f)+Pigment{13,18,12}*haze;
        char symbol=' ';
        if(fleck<.003f+.013f*haze)symbol=grain(k+909u)<.84f?'.':'\'';
        auto& cell=canvas.sites[j*canvas.width+i];
        cell={byte(water.r),byte(water.g),byte(water.b),mark(symbol),-127,0};

        const float brink=floorEdge(x)+.033f*(noise(21*x,3.5f,7202)-.45f);
        if(y<brink-.024f)continue;

        // A receding plane makes the ripple spacing and the sand grain
        // compress naturally into the suspended colour at the far bank.
        const float distance=1.f/std::max(.10f,y-.477f);
        const float worldX=(x-.53f)*distance;
        const float worldY=distance*.59f;
        const float roll=stoneNoise(worldX*2.9f,worldY*2.4f,2233);
        const float drift=noise(worldX*5.3f+2.5f*roll,worldY*10.6f,2183);
        const float ridge=.5f+.5f*std::sin(29*worldY+4.6f*worldX+6.7f*roll);
        const float shoulder=smooth(brink,.96f,y);
        const float ragged=.050f*(roll-.5f)+.024f*(drift-.5f);
        const float left=.052f+.268f*smooth(.59f,.98f,y)+.072f*std::sin(12.f*y-.91f)+ragged;
        const float right=.843f-.134f*smooth(.58f,.89f,y)+.117f*smooth(.87f,1.02f,y)
            +.047f*std::sin(17*y+.22f)+ragged;
        const float bank=std::max(smooth(left+.035f,left-.025f,x),smooth(right-.032f,right+.027f,x));
        const float umb=(.27f+.73f*roll)*bank;
        const float flood=std::exp(-6.8f*std::pow(x-.59f+.14f*(1-y),2.f));
        const float shoal=.5f+.5f*std::sin(7.6f*worldY+3.9f*worldX+3.4f*roll);
        const float mottles=.76f+.24f*roll+.10f*drift+.058f*ridge+.047f*shoal;
        Pigment sand=blend({130,170,145},{230,229,186},.33f+.67f*flood);
        sand=sand*mottles+Pigment{16,15,8}*(shoulder-.29f);
        const Pigment sill=blend({36,87,62},{119,158,74},roll);
        sand=blend(sand,sill,umb*.97f);
        sand=blend(sand,water,.68f*smooth(.830f,brink,y));
        sand=sand*(.946f+.108f*fleck);
        const float flake=grain(k+8271);
        char sandMark=' ';
        if(flake<.26f+.27f*shoulder+.11f*drift){
            sandMark=fleck>.77f?'\'':fleck<.23f?',':'.';
            if(flake<.116f&&shoulder>.18f)sandMark=fleck<.36f?':':ridge>.54f?'-':'.';
            if(ridge>.84f&&flake<.20f&&drift>.51f)sandMark='_';
            if(bank>.66f&&fleck>.77f)sandMark=';';
        }
        canvas.put(i,j,sand,sandMark,int(std::lround(100*groundDepth(y))),3,
                   smooth(brink-.024f,brink+.034f,y));
    }
}

inline void stone(Canvas& canvas,float cx,float base,float width,float height,
                  float lean,float moss,uint32_t seed) {
    const float center=base-.47f*height;
    const float halfWidth=width*.5f,halfHeight=height*.54f;
    const float ground=groundDepth(base);
    const int xmin=canvas.col(cx-halfWidth*1.5f),xmax=canvas.col(cx+halfWidth*1.5f)+1;
    const int ymin=canvas.row(base-height*1.13f),ymax=canvas.row(base+height*.29f)+1;
    const float far=smooth(.90f,.64f,base);
    const Pigment color=blend({140,137,110},{186,179,139},grain(seed+281));
    const float pixelSpan=std::max(1.f/(halfWidth*canvas.width),1.f/(halfHeight*canvas.height));
    const float softEdge=std::clamp(.02f+.41f*pixelSpan,.028f,.87f);
    for(int j=ymin;j<std::min(canvas.height,ymax);++j){
        const float y=canvas.y(j),v=(y-center)/halfHeight;
        for(int i=xmin;i<std::min(canvas.width,xmax);++i){
            const float x=canvas.x(i);
            const float u=(x-cx)/halfWidth+lean*v;
            const float field=stoneNoise((u+lean)*2.6f,v*3.2f,seed);
            const float stratum=.70f*u+.96f*v+.26f*(field-.5f);
            const float rift=std::sin(26*stratum+2.1f*field+7.3f*grain(seed+3010));
            const float fissure=smooth(.60f,.98f,rift)*smooth(.22f,.66f,field);
            const float flat=std::pow(std::abs(u),2.4f)+std::pow(std::abs(v-.08f*u),2.4f);
            const float size=1.f+(field-.49f)*.59f-.07f*rift;
            const float cover=smooth(size+softEdge,size-softEdge,flat);
            auto& cell=canvas.sites[j*canvas.width+i];
            if(cover<.035f){
                if(cell.tag!=3)continue;
                const float cast=std::pow((u-.53f)*.75f,2.f)+std::pow((v-.91f)*1.55f,2.f);
                const float shade=.20f*smooth(1.10f,.06f,cast);
                if(shade>.02f){
                    cell.r=byte(cell.r*(1-shade));
                    cell.g=byte(cell.g*(1-shade*.80f));
                    cell.b=byte(cell.b*(1-shade*.68f));
                }
                continue;
            }
            const float dust=grain(uint32_t(i)*4271u+uint32_t(j)*23971u+seed);
            const float boulder=std::sqrt(std::max(.015f,1-flat*.91f));
            const float plate=.09f*std::cos(6.8f*u+8.2f*v+field*2)+.17f*(field-.5f);
            const float face=clip(.64f-.27f*u-.47f*v+.22f*boulder+plate);
            const float crumb=.84f+.23f*noise(u*11,v*13,seed+237)+.10f*(dust-.5f);
            const float streak=smooth(.49f,.90f,std::sin(13*stratum+8*field))*.12f;
            Pigment ink=color*((.46f+.77f*face+streak-.20f*fissure)*crumb)
                +Pigment{-16,11,14}*(1-face);
            const float film=stoneNoise(3.6f*u,5.5f*v,seed+13769)+.25f*(1-v)-.34f*fissure;
            const float velvet=moss*smooth(.55f,.78f,film);
            const Pigment mossGreen=blend({35,90,53},{165,190,81},face*.83f+.13f*dust);
            ink=blend(ink,mossGreen,velvet);
            ink=blend(ink,{56,135,111},.43f*far);
            char ch=' ';
            if(fissure>.48f&&dust<.76f)ch=dust>.29f?'/':';';
            else if(velvet>.41f&&dust<.72f)ch=dust<.27f?':':dust<.45f?'\'':'.';
            else if(dust<.61f)ch=streak>.061f&&dust<.34f?'_':dust<.23f?',':'.';
            const int z=int(std::lround(100*(ground+.010f+.034f*boulder+.017f*v)));
            canvas.put(i,j,ink,ch,z,1,cover);
        }
    }
}

inline void mineralBanks(Canvas& canvas) {
    Seeds seeds{282321};
    // Rounded limestone at the edge, a low gravel spit across the glade,
    // and one close, partly cropped shelf give the basin its scale.
    const float shelves[][7]={
        {.009f,.731f,.123f,.098f,-.15f,.79f,7209},
        {.087f,.754f,.100f,.116f,.26f,.88f,3012},
        {.124f,.790f,.117f,.102f,-.27f,.80f,7702},
        {.257f,.797f,.097f,.068f,.29f,.66f,2150},
        {.315f,.840f,.069f,.048f,-.18f,.52f,9472},
        {.203f,.870f,.161f,.114f,-.34f,.83f,1100},
        {.113f,.938f,.182f,.121f,.16f,.86f,5137},
        {.018f,1.018f,.149f,.117f,-.25f,.80f,6688},
        {.716f,.697f,.056f,.028f,.12f,.51f,8642},
        {.769f,.740f,.079f,.052f,.19f,.78f,5290},
        {.844f,.749f,.071f,.070f,-.24f,.90f,3348},
        {.915f,.843f,.148f,.092f,.23f,.84f,1332},
        {.978f,.864f,.118f,.105f,-.21f,.89f,4472},
        {.853f,.899f,.130f,.067f,-.08f,.71f,3009},
        {.894f,.979f,.172f,.068f,.37f,.80f,2699},
        {.683f,.797f,.068f,.042f,.22f,.62f,6940},
        {.703f,.818f,.057f,.027f,-.24f,.51f,5727},
        {.408f,.925f,.041f,.024f,-.12f,.14f,5659},
    };
    for(const auto& s:shelves)stone(canvas,s[0],s[1],s[2],s[3],s[4],s[5],uint32_t(s[6]));
    for(int n=0;n<395;n++){
        const float y=seeds.between(.601f,1.023f);
        const float x=seeds.between(-.02f,1.02f);
        if(y<floorEdge(x)+.009f)continue;
        const float cluster=stoneNoise(x*19.7f+.9f*y,y*19.9f,22180);
        if(cluster<.51f&&seeds.unit()<.76f)continue;
        const float q=smooth(.57f,1.f,y);
        const float size=seeds.between(.33f,1.25f);
        const float width=(.0023f+.018f*q*q)*size*size;
        const float height=width*seeds.between(.32f,.76f);
        stone(canvas,x,y,width,height,seeds.between(-.23f,.23f),seeds.between(0.f,.57f),seeds.next++);
    }
}

inline void branch(Canvas& canvas,float x,float y,float dx,float dy,float start,float end,
                   float bow,float from,float to,uint32_t seed) {
    constexpr float aspect=16.f/9.f;
    const float length=std::hypot(dx*aspect,dy);
    const float ex=dx*aspect/length,ey=dy/length;
    const float pad=std::max(start,end)+std::abs(bow)+.005f;
    const int left=canvas.col(x+std::min(0.f,dx)-pad/aspect);
    const int right=canvas.col(x+std::max(0.f,dx)+pad/aspect);
    const int top=canvas.row(y+std::min(0.f,dy)-pad);
    const int bottom=canvas.row(y+std::max(0.f,dy)+pad);
    for(int j=top;j<=bottom&&j<canvas.height;++j)for(int i=left;i<=right&&i<canvas.width;++i){
        const float rx=(canvas.x(i)-x)*aspect,ry=canvas.y(j)-y;
        const float q=(rx*ex+ry*ey)/length,t=clip(q);
        const float crossing=ry*ex-rx*ey;
        const float grainLine=stoneNoise(8*t,27*crossing,seed+7031)-.5f;
        const float side=crossing-bow*4*t*(1-t)-.003f*grainLine;
        const float radius=blend(start,end,t)*(1+.30f*grainLine);
        const float radial=std::hypot(side,length*(q-t));
        const float coverage=clip(.56f+(radius-radial)*canvas.width/aspect);
        if(coverage<.03f)continue;
        const float turn=std::clamp(side/radius,-1.1f,1.1f);
        const float fibers=noise(21*t,2.2f*turn+4*grainLine,seed+9621);
        const float furrow=smooth(.64f,.83f,std::sin(15*turn+.85f*std::sin(11*t)+4.2f*grainLine));
        const float shoulder=clip(.55f-.47f*turn+.19f*std::sqrt(std::max(0.f,1-turn*turn)));
        const float fuzz=smooth(.52f,.73f,stoneNoise(18*t,5*turn,seed)+.18f*shoulder);
        const Pigment bark=blend({51,75,62},{167,152,111},shoulder)
            *(.84f+.29f*fibers-.18f*furrow);
        const Pigment fur=blend({39,102,59},{163,181,79},shoulder);
        const float turnSlope=4*bow*(1-2*t)/length;
        const float speck=grain(seed+uint32_t(i)*14183u+uint32_t(j)*67979u);
        const char trace=strokeMark(ex-ey*turnSlope,ey+ex*turnSlope);
        const char ch=fuzz>.51f?(speck<.33f?'\'':'.'):
            (furrow>.23f||speck<.29f)?trace:speck<.58f?'.':' ';
        const int z=int(std::lround(100*(blend(from,to,t)+.012f*shoulder)));
        canvas.put(i,j,blend(bark,fur,.81f*fuzz),ch,z,1,coverage);
    }
}

inline void fallenWood(Canvas& canvas) {
    // A weathered branch lies diagonally through the left bank. New
    // leaves and the limestone ledge break up its outline.
    branch(canvas,.072f,.981f,.260f,-.176f,.024f,.002f,.038f,.49f,.043f,81537);
    branch(canvas,.210f,.883f,.068f,-.155f,.012f,.001f,.023f,.31f,-.03f,17032);
    branch(canvas,.266f,.844f,.100f,-.037f,.0065f,.0007f,-.012f,.185f,.026f,36291);
}

using Plants=aquarium::Plants;

struct Green { Pigment shadow,light; };

constexpr Green greens[]={
    {{35,106,86},{126,194,138}}, // Far ribbons in the spring.
    {{27,92,55},{137,206,89}},   // Bottle green.
    {{43,123,58},{169,226,107}}, // Apple green.
    {{52,104,53},{187,204,92}},  // Gold along a turning leaf.
    {{24,84,64},{118,187,119}},  // Cool face.
    {{66,132,66},{193,218,100}}, // New growth.
};

inline Pigment plantColor(const Plants::Stroke& s,float tone) {
    return blend({float(s.lo[0]),float(s.lo[1]),float(s.lo[2])},
                 {float(s.hi[0]),float(s.hi[1]),float(s.hi[2])},clip(tone));
}

inline void stillBlade(Canvas& canvas,const Plants::Stroke& s,uint32_t seed) {
    constexpr float aspect=16.f/9.f,pi=3.141592653589793f;
    const int depth=int(std::lround(s.z*100));
    const bool grass=s.style==Plants::Grass;
    const float phase=6.28319f*grain(seed);
    const float base=s.tone/255.f;
    for(int j=canvas.row(s.y+s.dy-1.f/canvas.height);
        j<std::min(canvas.height,canvas.row(s.y)+1);++j){
        const float t=(canvas.y(j)-s.y)/s.dy;
        if(t<=0||t>=1)continue;
        const float bow=std::sin(pi*t);
        const float curl=smooth(.56f,1.f,t);
        const float x=s.x+s.dx*t+s.bend*bow+s.curl*curl;
        const float angle=std::cos(pi*t);
        const float u=clip((t-.56f)/.44f);
        const float slope=-(s.dx+s.bend*pi*angle+s.curl*6*u*(1-u)/.44f)*aspect/-s.dy;
        const float fold=grass?1.f:.80f+.20f*std::cos(8.9f*t+phase);
        const float growth=grass?.80f+.20f*bow:.33f+.67f*smooth(.0f,.26f,t);
        const float taper=grass?1.f-.92f*t*t:1.f-.99f*smooth(.59f,1.f,t);
        const float span=s.width*fold*growth*taper*std::min(1.65f,std::sqrt(1+slope*slope));
        const float margin=.73f/canvas.width;
        const float sheen=.5f+.48f*std::cos(5.f*t+phase);
        const char trace=strokeMark(slope,1);
        const float notches=std::pow(clip((std::sin(88*t+phase)+.2f)*.82f),6.f);
        for(int i=canvas.col(x-span-margin);i<std::min(canvas.width,canvas.col(x+span+margin)+1);++i){
            const float side=(canvas.x(i)-x)/(span+.23f/canvas.width);
            const float brow=clip(1-2.9f*std::abs(side+.38f*(sheen-.5f)));
            const float fray=notches*std::max(0.f,side)*t*.18f;
            const float coverage=clip(.57f+(span-std::abs(canvas.x(i)-x)-span*fray)*canvas.width);
            if(coverage<.04f)continue;
            const float fleck=grain(seed+uint32_t(t*1637)+uint32_t((side+4)*31)*277);
            const float face=grass?0.f:.13f*(sheen-.57f)*side-.091f*clip(side);
            const float tone=base+.23f*t+.19f*brow*sheen-.14f*std::abs(side)+face+.088f*(fleck-.5f);
            char letter=trace;
            if(t>.79f&&span*canvas.width<.62f)letter='\'';
            else if(span*canvas.width>1.34f&&brow<.31f)
                letter=fleck<.23f?':':fleck<.52f?'.':' ';
            canvas.put(i,j,plantColor(s,tone),letter,depth,2,coverage*.97f);
        }
    }
}

inline void stillLeaf(Canvas& canvas,const Plants::Stroke& s,uint32_t seed) {
    constexpr float aspect=16.f/9.f;
    const int depth=int(std::lround(s.z*100));
    const bool stem=s.style==Plants::Stem;
    const bool square=s.style==Plants::Oval;
    const bool ruffle=s.style==Plants::Ruffled;
    const float centerX=s.x*aspect;
    const float dx=s.dx*aspect,dy=s.dy;
    const float length=std::hypot(dx,dy),ex=dx/length,ey=dy/length;
    const float margin=s.width*1.2f+std::abs(s.bend)+aspect/canvas.width;
    const float grainBias=grain(seed+971);
    const float sideLight=ex>.31f*ey?1.f:-1.f;
    for(int j=canvas.row(s.y+std::min(0.f,dy)-margin);
        j<std::min(canvas.height,canvas.row(s.y+std::max(0.f,dy)+margin)+1);++j){
        const float y=canvas.y(j)-s.y;
        const float center=std::abs(ey)>.26f?y*ex/ey:0.f;
        const float band=std::abs(ey)>.26f?margin/std::abs(ey):2.f;
        const float lo=std::max(std::min(0.f,dx)-margin,center-band);
        const float hi=std::min(std::max(0.f,dx)+margin,center+band);
        for(int i=canvas.col((centerX+lo)/aspect);
            i<std::min(canvas.width,canvas.col((centerX+hi)/aspect)+1);++i){
            const float x=canvas.x(i)*aspect-centerX,t=(x*ex+y*ey)/length;
            if(t<0||t>1)continue;
            const float arc=4*t*(1-t);
            const float side=y*ex-x*ey-s.bend*arc;
            float radius=s.width*arc*(1.19f-.34f*t);
            if(square||ruffle)radius=s.width*std::sqrt(arc)*(1.16f-.43f*t);
            if(ruffle)radius*=1+.13f*std::sin(t*49.f+(side<0?1.2f:0.f));
            if(stem)radius=blend(s.width,s.curl,t);
            const float edge=std::abs(side);
            const float cover=clip(.58f+(radius-edge)*canvas.width/aspect);
            if(cover<.045f)continue;

            const float local=side/(radius+.001f);
            const float tilt=4*s.bend*(1-2*t)/length;
            const float dex=ex-ey*tilt,dey=ey+ex*tilt;
            const float seedlet=grain(seed+uint32_t(t*631)+uint32_t((local+5)*21)*463u);
            const bool midrib=edge<aspect*.68f/canvas.width;
            const float veinClock=t*(square?5.9f:7.8f)-.51f*std::abs(local)+.19f*grainBias;
            const float veins=veinClock-std::floor(veinClock);
            const bool vein=veins>.86f&&t>.17f&&t<.94f&&std::abs(local)<.88f;
            const float shoulder=clip(1-2.3f*std::pow(local*sideLight+.40f-.27f*t,2.f));
            const float tone=s.tone/255.f+.24f*shoulder-.17f*local*sideLight
                +.18f*midrib+.075f*vein+.12f*(t-.45f)+.076f*(seedlet-.5f)-.071f;
            char letter=' ';
            if(stem||midrib)letter=strokeMark(dex,dey);
            else if(vein)letter=strokeMark(dex-sideLight*dey,dey+sideLight*dex);
            else if(seedlet<.35f)letter=shoulder>.41f?'.':':';
            else if(seedlet<.60f&&edge>radius-.77f*aspect/canvas.width&&side*sideLight<0)
                letter=strokeMark(dex,dey);
            canvas.put(i,j,plantColor(s,tone),letter,depth,2,cover*.98f);
        }
    }
}

struct Shoot {
    Plants::Root root;
    float depth;
    bool moving;
    std::vector<Plants::Stroke> strokes;

    void stroke(float x,float y,float dx,float dy,float width,float bend,
                float curl,float layer,Green ink,float tone,Plants::Style style) {
        const Pigment lo=ink.shadow,hi=ink.light;
        strokes.push_back({x,y,dx,dy,width,bend,curl,layer,0,
            {byte(lo.r),byte(lo.g),byte(lo.b)},{byte(hi.r),byte(hi.g),byte(hi.b)},
            byte(tone*255),uint8_t(style),{}});
    }
};

struct Grove {
    Canvas& canvas;
    Plants& plants;
    std::vector<Shoot> shoots;
    Seeds seeds{205315};

    Shoot& root(float x,float y,float reach,float flex,float z,bool animated) {
        shoots.push_back({{x,y,reach,flex},z,animated,{}});
        return shoots.back();
    }

    Green pigment(unsigned variety,float z) {
        const float veil=smooth(-.33f,-.97f,z);
        const float gain=seeds.between(.91f,1.115f);
        const auto ink=greens[variety];
        return {blend(ink.shadow,{67,141,124},veil*.67f)*gain,
                blend(ink.light,{137,194,150},veil*.68f)*gain};
    }

    void ribbons(float cx,float cy,float spreadX,float spreadY,float height,
                 float halfWidth,float current,int roots,int leaves,int variety,
                 float animation) {
        for(int n=0;n<roots;n++){
            const float nose=seeds.between(-1,1);
            const float x=cx+spreadX*nose;
            const float y=cy+spreadY*seeds.between(-1,1);
            const float rise=std::min(y-.157f,height*seeds.between(.56f,1.18f)*
                                               (1-.24f*std::abs(nose)));
            const float depth=groundDepth(y)+.028f;
            auto& tuft=root(x,y,rise,seeds.between(.086f,.177f),depth,seeds.unit()<animation);
            const bool wiry=halfWidth<.00225f;
            const int blades=seeds.count(std::max(2,leaves-2),leaves+2);
            for(int blade=0;blade<blades;blade++){
                const float h=rise*seeds.between(.37f,.98f);
                const float w=halfWidth*seeds.between(.46f,1.24f)*(h/rise*.43f+.57f);
                const float drift=seeds.between(-.35f,.32f)+current;
                const float sweep=seeds.between(-.19f,.20f)*h;
                const float shoulder=seeds.between(-.20f,.16f)*h;
                const unsigned color=seeds.unit()<.69f?unsigned(variety):
                    variety==0?unsigned(seeds.count(0,4)):unsigned(seeds.count(1,5));
                tuft.stroke(x+seeds.between(-.006f,.006f),y,drift*h,-h,w,sweep,shoulder,
                            depth+seeds.between(-.012f,.018f),
                            pigment(color,depth),seeds.between(.28f,.65f),
                            wiry?Plants::Grass:Plants::Ribbon);
            }
        }
    }

    void canopy() {
        constexpr float tall[][8]={
            {.047f,.896f,.104f,-.790f,.0112f,-.063f,.014f,.57f},
            {.071f,.905f,.195f,-.748f,.0088f,-.038f,.032f,.54f},
            {.104f,.934f,.117f,-.701f,.0102f,.045f,-.029f,.47f},
            {.112f,.923f,.236f,-.606f,.0093f,-.057f,.012f,.50f},
            {.149f,.914f,.190f,-.519f,.0068f,.053f,-.030f,.60f},
        };
        unsigned index=0;
        for(const auto& blade:tall){
            const float z=groundDepth(blade[1])+.07f;
            auto& reed=root(blade[0],blade[1],-blade[3],.101f,z,true);
            reed.stroke(blade[0],blade[1],blade[2],blade[3],blade[4],blade[5],blade[6],
                        z,pigment(index++%3==0?2:1,z),blade[7],Plants::Ribbon);
        }

        constexpr float broad[][8]={
            {.944f,.896f,-.096f,-.434f,.029f,-.043f,.61f,.35f},
            {.899f,.888f,-.157f,-.326f,.027f,-.060f,.50f,.33f},
            {.914f,.923f,-.206f,-.197f,.027f,.051f,.57f,.42f},
            {.973f,.944f,-.032f,-.412f,.038f,.039f,.43f,.32f},
        };
        for(const auto& leaf:broad){
            const float z=groundDepth(leaf[1])+.075f;
            const float sx=leaf[2]*leaf[7],sy=leaf[3]*leaf[7];
            auto& reed=root(leaf[0],leaf[1],-leaf[3],.092f,z,true);
            const auto ink=pigment(index++%3==0?2:4,z);
            reed.stroke(leaf[0],leaf[1],sx,sy,.0033f,0,.0023f,z,ink,.38f,Plants::Stem);
            reed.stroke(leaf[0]+sx,leaf[1]+sy,leaf[2]-sx,leaf[3]-sy,leaf[4],leaf[5],
                        0,z,ink,leaf[6],Plants::Ruffled);
        }
    }

    void whorl(float cx,float cy,float spreadX,float spreadY,float height,
               float tilt,int count,int variety,float animation) {
        for(int n=0;n<count;n++){
            const float x=cx+spreadX*seeds.between(-1,1);
            const float y=cy+spreadY*seeds.between(-1,1);
            const float h=std::min(y-.177f,height*seeds.between(.51f,1.20f));
            const float depth=groundDepth(y)+.035f;
            auto& stem=root(x,y,h,seeds.between(.073f,.173f),depth,seeds.unit()<animation);
            const float slant=h*(tilt+seeds.between(-.19f,.18f));
            const float bent=h*seeds.between(-.19f,.13f);
            const float stemWidth=.00064f+.00365f*h;
            const auto ink=pigment(variety,depth);
            const auto tips=pigment(variety==0?0:5,depth);
            const int nodes=seeds.count(5,9);
            float sx=x,sy=y,sw=stemWidth;
            for(int i=0;i<nodes;i++){
                const float t=float(i+1)/nodes;
                const float qx=x+slant*t+bent*std::sin(3.14159f*t),qy=y-h*t;
                const float qw=stemWidth*(1-.49f*t);
                stem.stroke(sx,sy,qx-sx,qy-sy,sw,0,qw,depth,
                            ink,seeds.between(.31f,.55f),Plants::Stem);
                sx=qx;
                sy=qy;
                sw=qw;
                if(i==0&&seeds.unit()<.58f)continue;
                const float flare=smooth(.0f,.33f,t)*(1-.77f*std::pow(t,3.1f));
                const float phase=seeds.between(-.13f,.11f);
                const int tipsInWhorl=seeds.count(2,4);
                for(int petal=0;petal<tipsInWhorl;petal++){
                    const float side=petal%2?1.f:-1.f;
                    const float branch=seeds.between(.043f,.156f)*h*side*flare;
                    const float stalk=h*seeds.between(-.151f,-.008f)*(.56f+.44f*flare);
                    const float radius=h*seeds.between(.008f,.018f)*(1-.37f*t);
                    const float curl=h*side*(phase+.21f)*seeds.between(.041f,.101f);
                    stem.stroke(qx,qy,branch,stalk,std::max(.00038f,radius),curl,0,
                                depth+.008f+.008f*side,
                                t>.72f?tips:ink,seeds.between(.32f,.68f),Plants::Leaf);
                }
            }
        }
    }

    void rosettes(float cx,float cy,float spreadX,float spreadY,float height,
                  int count,int variety,float animation) {
        for(int n=0;n<count;n++){
            const float x=cx+spreadX*seeds.between(-1,1);
            const float y=cy+spreadY*seeds.between(-1,1);
            const float h=height*seeds.between(.62f,1.22f);
            const float depth=groundDepth(y)+.048f;
            auto& leaves=root(x,y,h,seeds.between(.061f,.139f),depth,seeds.unit()<animation);
            const int leafCount=seeds.count(5,10);
            for(int k=0;k<leafCount;k++){
                const float side=k%2?1.f:-1.f;
                const float reach=h*seeds.between(.30f,.82f);
                const float endX=h*seeds.between(.14f,.64f)*side;
                const float length=std::hypot(endX,reach);
                const float stalk=seeds.between(.20f,.57f);
                const float lx=x+endX*stalk,ly=y-reach*stalk;
                const float z=depth+seeds.between(-.009f,.034f);
                const float face=seeds.between(.24f,.71f);
                const auto ink=pigment(seeds.unit()>.29f?variety:5,z);
                leaves.stroke(x,y,lx-x,ly-y,h*.011f,0,h*.006f,z,
                              ink,face-.07f,Plants::Stem);
                leaves.stroke(lx,ly,endX*(1-stalk),-reach*(1-stalk),
                              length*seeds.between(.078f,.156f),-side*h*seeds.between(.019f,.091f),
                              0,z,ink,face,seeds.unit()<.44f?Plants::Ruffled:Plants::Oval);
            }
        }
    }

    void finish() {
        std::stable_sort(shoots.begin(),shoots.end(),
                         [](const Shoot& a,const Shoot& b){return a.depth<b.depth;});
        constexpr unsigned movingBudget=1664;
        unsigned movingStrokes=0;
        for(const auto& shoot:shoots){
            if(shoot.moving)movingStrokes+=unsigned(shoot.strokes.size());
        }
        plants={};
        plants.version=Plants::format;
        plants.backdrop=13;
        // Preserve the motion of the close leaves and bake excess distant
        // shoots into the backdrop, where their current is hard to see.
        for(const auto& shoot:shoots){
            if(shoot.moving&&movingStrokes<=movingBudget){
                const auto index=uint16_t(plants.rootCount++);
                plants.roots[index]=shoot.root;
                for(auto s:shoot.strokes){
                    s.root=index;
                    // Runtime exposure applies to the separately drawn ink.
                    for(int k=0;k<3;k++){s.lo[k]=byte(s.lo[k]*.78f);s.hi[k]=byte(s.hi[k]*.78f);}
                    plants.strokes[plants.strokeCount++]=s;
                }
            }else{
                if(shoot.moving)movingStrokes-=unsigned(shoot.strokes.size());
                for(const auto& s:shoot.strokes){
                    if(s.style>=Plants::Ribbon)stillBlade(canvas,s,seeds.next++);
                    else stillLeaf(canvas,s,seeds.next++);
                }
            }
        }
    }
};

inline void plantBanks(Grove& bank) {
    // The far meadow breaks into blue-green silhouettes across the basin.
    bank.ribbons(.15f,.633f,.203f,.024f,.177f,.00155f,.19f,49,5,0,0);
    bank.ribbons(.33f,.629f,.077f,.019f,.114f,.00109f,.21f,28,4,0,0);
    bank.ribbons(.422f,.618f,.084f,.019f,.078f,.00097f,.25f,20,4,0,0);
    bank.ribbons(.543f,.627f,.055f,.018f,.056f,.00093f,.20f,12,4,0,0);
    bank.ribbons(.637f,.628f,.104f,.019f,.102f,.00104f,.13f,34,4,0,0);
    bank.ribbons(.81f,.642f,.096f,.033f,.128f,.00167f,.13f,39,5,0,0);
    bank.ribbons(.954f,.666f,.098f,.026f,.231f,.00205f,.03f,33,6,0,0);
    bank.whorl(.239f,.657f,.040f,.025f,.177f,.30f,11,0,0);
    bank.whorl(.846f,.662f,.118f,.019f,.160f,.12f,16,0,0);

    // The mixed stand on the left has long, pliant submerged leaves.
    bank.ribbons(.015f,.772f,.066f,.044f,.422f,.00425f,.19f,24,6,1,.33f);
    bank.ribbons(.099f,.769f,.061f,.053f,.370f,.00497f,.29f,21,6,2,.62f);
    bank.ribbons(.164f,.805f,.060f,.039f,.268f,.00412f,.20f,19,6,4,.43f);
    bank.ribbons(.071f,.933f,.089f,.051f,.479f,.00743f,.29f,14,7,1,.76f);
    bank.ribbons(-.047f,.902f,.067f,.041f,.609f,.00684f,.22f,8,7,3,.84f);
    bank.ribbons(.246f,.752f,.049f,.031f,.168f,.00214f,.27f,12,5,2,.35f);
    bank.whorl(.130f,.834f,.058f,.040f,.269f,.27f,10,4,.56f);
    bank.whorl(.212f,.811f,.056f,.030f,.227f,.28f,10,2,.65f);
    bank.whorl(.287f,.73f,.030f,.025f,.097f,.26f,8,1,.23f);
    bank.rosettes(.088f,.925f,.073f,.036f,.178f,12,4,.58f);
    bank.rosettes(.243f,.890f,.058f,.048f,.123f,14,1,.47f);

    // The other bank is lower and farther away. Its grassy points turn
    // out along the pale gravel spit, leaving a continuous swimming lane.
    bank.ribbons(.841f,.711f,.088f,.028f,.211f,.00276f,.14f,22,6,4,.35f);
    bank.ribbons(.916f,.743f,.050f,.021f,.297f,.00385f,.04f,19,6,2,.57f);
    bank.ribbons(1.008f,.825f,.080f,.034f,.389f,.00471f,-.11f,16,7,4,.50f);
    bank.ribbons(.792f,.760f,.042f,.022f,.143f,.00236f,.30f,14,5,1,.49f);
    bank.ribbons(.925f,.875f,.072f,.039f,.270f,.00497f,-.09f,12,6,2,.58f);
    bank.whorl(.804f,.782f,.052f,.039f,.160f,.04f,10,3,.58f);
    bank.whorl(.934f,.813f,.048f,.037f,.286f,-.19f,9,4,.59f);
    bank.rosettes(.959f,.939f,.060f,.041f,.230f,13,1,.61f);
    bank.rosettes(.868f,.948f,.053f,.045f,.124f,12,2,.56f);

    // Short seedlings follow cracks in the limestone and spill into the
    // margins in small patches, with stretches of exposed sand between.
    bank.ribbons(.039f,.986f,.099f,.043f,.099f,.00157f,.02f,38,5,2,.10f);
    bank.ribbons(.163f,.913f,.064f,.048f,.084f,.00143f,.14f,29,5,1,.10f);
    bank.ribbons(.295f,.814f,.037f,.028f,.060f,.00119f,.06f,22,4,2,0);
    bank.ribbons(.344f,.787f,.016f,.017f,.043f,.00102f,.21f,7,4,5,0);
    bank.ribbons(.357f,.936f,.042f,.038f,.045f,.00107f,.18f,19,4,2,.10f);
    bank.ribbons(.701f,.722f,.052f,.030f,.072f,.00115f,.18f,22,4,3,.10f);
    bank.ribbons(.770f,.844f,.066f,.032f,.080f,.00131f,.16f,32,5,2,.14f);
    bank.ribbons(.921f,.989f,.108f,.048f,.113f,.00175f,.06f,35,6,1,.12f);
    bank.rosettes(.629f,.703f,.030f,.013f,.049f,8,2,.12f);
    bank.rosettes(.713f,.825f,.029f,.020f,.067f,9,4,.15f);
    bank.rosettes(.315f,.886f,.043f,.034f,.057f,13,3,.08f);
    bank.rosettes(.058f,.775f,.067f,.030f,.108f,11,2,0);
    bank.canopy();
}

} // namespace detail

inline void grove(int width,int height,aquarium::Site* cells,aquarium::Plants& plants) {
    detail::Canvas canvas{width,height,cells};
    detail::riverbed(canvas);
    detail::fallenWood(canvas);
    detail::mineralBanks(canvas);
    detail::Grove bed{canvas,plants,{}};
    detail::plantBanks(bed);
    bed.finish();
}

} // namespace springgrove
