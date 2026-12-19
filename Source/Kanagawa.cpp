#include "Scene.hpp"
#include <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
using V=simd_float4;
using RGB=simd_float3;
constexpr float pi=3.14159265358979323846f, tau=2*pi;
constexpr int W=1200,H=806;
constexpr float paperWidth=600, paperHeight=403;
float sq(float x){return x*x;}
float unit(float x) {return std::clamp(x,0.f,1.f);}
float mix(float a,float b,float t){return a+t*(b-a);}
float smooth(float a,float b,float x){float s=unit((x-a)/(b-a));return s*s*(3-2*s);}
float fade(float x,float lo,float hi,float feather){return smooth(lo-feather,lo,x)*smooth(hi+feather,hi,x);}
uint32_t scramble(uint32_t x) {
    x^=x>>16; x*=0x7feb352dU; x^=x>>15; x*=0x846ca68bU;
    return x^(x>>16);
}
float random01(uint32_t k) {return (scramble(k)>>8)*(1.f/16777216);}

struct WavePoint {float x,y;};
struct Hull {float cx,cy,heave,rock,phase;};
// The three oshiokuri-bune. Pitch about each hull's own centre, using the
// local swell phase. Profiles include the visible crew and both raised bows.
constexpr Hull boats[]={{78,260,6.5f,.066f,.74f},{432,287,4.1f,.031f,2.f},{370,358,7.8f,.051f,3.5f}};
struct Section {float x,deck,keel;};
constexpr Section left[]={{16,190,201},{28,203,224},{56,233,262},{77,245,285},{106,259,296},{123,266,291},{150,273,275}};
constexpr Section far[]={{330,277,281},{365,290,302},{386,291,310},{428,287,305},{476,262,288},{509,235,266},{545,210,216}};
constexpr Section front[]={{244,305,316},{282,333,356},{323,347,382},{352,352,388},{390,354,387},{420,350,381},{461,344,374},{491,346,355}};
template<size_t N> float boatMask(float x,float y,const Section(&s)[N]){
    if(x<s[0].x-15 || x>s[N-1].x+15) return 0;
    size_t k=1;
    while(k+1<N && s[k].x<x) ++k;
    auto a=s[k-1],b=s[k];
    float f=unit((x-a.x)/(b.x-a.x));
    return fade(x,s[0].x,s[N-1].x,15)*fade(y,mix(a.deck,b.deck,f)-3,mix(a.keel,b.keel,f)+3,15);
}

// Direction guides in print coordinates. Each streamline starts in a trough
// and follows a particular indigo rib. Arc length sets the travel time; the
// normal distance controls the strength, never the position of the glyph.
struct Current { float width, spacing, count, shift; std::initializer_list<WavePoint> points; };
const Current currents[]={
    // The four long upstrokes and the short outer roll.
    {5.2f,54,8,.1f,{{294,278},{264,255},{241,220},{231,186},{231,156},{241,139},{258,130}}},
    {7.4f,61,8,.5f,{{270,265},{241,236},{225,206},{212,170},{214,141},{225,118},{241,106}}},
    {6.2f,59,7,.2f,{{235,229},{217,204},{199,173},{193,150},{198,121},{211,99},{226,90}}},
    {5.2f,48,8,.7f,{{201,193},{185,163},{176,139},{179,119},{187,100},{201,89}}},
    {4.7f,47,7,.3f,{{177,146},{164,127},{168,111},{178,98}}},
    {3.7f,39,7,.9f,{{156,141},{146,126},{150,116},{160,105}}},
    // Smaller breakers between the big wave and the left hull.
    {6,50,6,.3f,{{187,241},{164,251},{136,245},{118,227},{111,207}}},
    {5,55,7,.6f,{{157,264},{116,251},{100,243},{89,219},{91,202}}},
    {4,48,8,.1f,{{116,247},{94,241},{72,223},{60,207}}},
    {4,38,7,.4f,{{84,235},{61,231},{40,216},{32,206}}},
    {5,45,6,.2f,{{166,224},{177,238},{190,237},{198,223},{194,201}}},
    // The long current under the boats sweeps right to left, then turns up.
    {7,80,9,.3f,{{654,367},{592,365},{533,377},{474,391},{408,399},{347,391},{299,369},{256,333},{242,313}}},
    {6.5f,74,10,.6f,{{645,391},{586,386},{541,390},{496,398},{433,406},{362,405},{300,386},{265,356},{233,323}}},
    {6.5f,57,9,.4f,{{349,362},{325,352},{294,331},{269,311},{248,278}}},
    {5,67,10,.65f,{{424,350},{379,348},{343,335},{315,312},{301,301}}},
    {5,67,9,.22f,{{491,329},{459,343},{421,357},{382,353},{353,337},{333,316}}},
    {6,84,9,.45f,{{651,215},{603,249},{573,270},{536,289},{492,301},{452,309},{386,313}}},
    {4.5f,53,8,.1f,{{643,254},{599,279},{561,299},{536,318},{502,332},{456,344}}},
    {5,64,9,.5f,{{660,300},{617,301},{567,315},{531,332},{493,337}}},
    {4,65,9,.8f,{{650,337},{612,341},{568,340},{510,359}}},
    // Foam curling back toward the foreground.
    {7,54,7,.8f,{{46,424},{50,398},{46,376},{36,358},{23,354}}},
    {5,48,6,.1f,{{90,410},{77,381},{69,349},{59,344}}},
    {5,54,8,.3f,{{166,419},{152,386},{151,360},{138,346}}},
    {5,49,7,.6f,{{246,432},{218,408},{204,381},{198,355}}}
};

struct Trail {float amplitude=0,phase=0,rate=0;};
Trail guide(float x,float y) {
    Trail best;
    for(const Current &line:currents){
        float along=0;auto it=line.points.begin();WavePoint a=*it++;
        for(;it!=line.points.end();++it){
            WavePoint b=*it;
            float vx=b.x-a.x,vy=b.y-a.y,len2=vx*vx+vy*vy,dist=sqrtf(len2);
            float f=unit(((x-a.x)*vx+(y-a.y)*vy)/len2);
            float d2=sq(x-a.x-f*vx)+sq(y-a.y-f*vy);
            float radius=line.width;
            if(d2<4*radius*radius) {
                float offset=((x-a.x)*vy-(y-a.y)*vx)/(dist*radius);
                float core=1-smooth(.01f,.32f,d2/(radius*radius));
                float braid=1-smooth(.01f,.16f,sq(offset-.82f));
                float veil=1-smooth(.1f,3.85f,d2/(radius*radius));
                float weight=veil*(.32f+.69f*core+.62f*braid);
                if(weight>best.amplitude) {
                    float s=along+f*dist;
                    float shear=.76f*offset+.2f*sinf(s*.08f);
                    best={weight,tau*(s/line.spacing+line.shift)+shear,line.count};
                }
            }
            along+=dist;a=b;
        }
    }
    return best;
}

struct Motion {
    // Scale the displacement of the original breaking-wave trajectory.
    // This keeps its timing while making the path one quarter as long at 25%.
    float sn,second,c,s,u,v;
    WavePoint decks[3]; float pitch[3];
    explicit Motion(float t) {
        sn=sinf(t); second=sinf(2*t);
        const float tilt=.235f*sn+.054f*second;
        c=cosf(tilt); s=sinf(tilt);
        u=13*sn-10*(1-cosf(t));
        v=23*(1-cosf(t))+6*sn;
        // Hulls heel by less than a degree, independent of crest amplitude.
        for(int k=0;k<3;k++){
            auto h=boats[k]; float p=h.phase;
            decks[k]={.42f*(sinf(2*t+p)-sinf(p)),
                      .18f*h.heave*(sinf(2*t+p)-sinf(p))+.12f*sinf(t)};
            pitch[k]=.125f*h.rock*(cosf(2*t+p)-cosf(p));
        }
    }
    WavePoint forward(float x,float y,float amplitude) const {
        return {x+amplitude*((x-244)*(c-1)-(y-202)*s+u),
                y+amplitude*((x-244)*s+(y-202)*(c-1)+v)};
    }
};

// An ink alphabet. Each character has a single foreground ink and one of a
// few woodblock grounds. A change of density therefore changes the glyph.
// The small, fixed palette keeps the idle sky quiet, even at 5K.
struct Mark { char ch; int color; int ground; };
constexpr Mark marks[]={
 {' ',0xf1dfbb,0},{'.',0xd8b581,0},{'\'',0xedd1a0,0},{'~',0xfbf0cf,0},
 {':',0xc0a47c,0},{';',0x94846e,0},{'!',0x7c7464,0},{'i',0x8a8274,1},
 {'t',0x6d6a61,1},{'x',0x53575a,1},{'X',0x45494f,2},{'#',0x363b45,2},
 {'-',0xbf8b5e,3},{'+',0xb86b48,3},{'=',0x955c40,3},{'H',0x714631,3},
 {'`',0xfffbed,4},{'*',0xfffff5,4},{'o',0xf7f4d8,5},{'c',0x71a4a7,5},
 {'^',0x528e9d,5},{'s',0x396b83,5},{'v',0x22517b,5},{'r',0x144371,4},
 {'1',0x113d65,6},{'7',0x0a3458,6},{'J',0x0d375d,6},{'K',0x0f4167,7},
 {'A',0x0d3b68,7},{'R',0x08294f,7},{'Z',0x061e40,8},{'N',0x062543,8},
 {'0',0x052542,8},{'8',0x051e3c,9},{'W',0x041c39,9},{'@',0x041933,9},
 {'%',0x0b3451,9},{'/',0x1d4a70,4},{'|',0x133455,0},{'[',0x16385c,4},
 {']',0xfff7db,5},{'<',0xfdf6e4,6},{'>',0xfffceb,8},{'?',0xfffce2,7},
 {'m',0x112848,10},{'&',0x17334f,10},{'B',0x1c4161,11},{'L',0x234c6c,11},
 {'j',0x425364,12},{'I',0x39465a,12},{'2',0x353e55,12},{'3',0x633e30,3},
 {'4',0xe4c68d,13},{'5',0xffedc9,13},{'6',0xfff7dd,13},{'9',0xc6a774,13},
 {'D',0xd9b782,14},{'F',0xe2c793,14},{'G',0xfbf2d9,14},{'O',0xf9edd3,14},
 {'P',0x98856c,15},{'Q',0x82735d,15},{'T',0xb9a687,15},{'U',0x8a775c,15},
 {'C',0x143153,10},{'S',0x1a3252,10},{'(',0x173b62,11},{')',0x193960,11},
 {'$',0x073162,8},{'V',0x052b56,8},{'M',0x6ba8bb,9},{'Y',0x4a93ad,9},
 {'a',0xf5f3db,5},{'u',0x97c6c4,4},{',',0x77a2a3,4},{'b',0x356988,5},
 {'d',0xddb173,12},{'e',0xe7976a,12},{'f',0xd2a064,12},{'g',0xf7e4bc,12},
 {'l',0x327998,9},{'n',0x4e9abb,9},{'k',0x71b4c9,8},{'}',0x93ccd9,8},
 {'{',0xbee6e2,7},{'y',0xf6f5d7,7}
};
struct Ink {float glyph; V rgba;};
const auto inks=[](){
    std::array<Ink,std::size(marks)> out{};
    for(size_t k=0;k<out.size();k++){
        const auto &m=marks[k];
        out[k]={float(m.ch-32),{float(m.color>>16)/255.f,float((m.color>>8)&255)/255.f,float(m.color&255)/255.f,float(m.ground)}};
    }
    return out;
}();
int tone(V pixel,float x,float y,float d,float hull){
    float r=pixel.x,g=pixel.y,b=pixel.z;
    float cool=b-r, dark=1-g;
    // Edge information from the print distinguishes the woodcut outlines
    // from the nearly neutral mist. Taper pairs of brackets around foam.
    float edge=pixel.w;
    int phase=std::clamp(int((d+.5f)*4),0,3);
    bool box=x<58 && y<128;
    // Quantize the paper by ink, never by a vertical cut through the sky.
    float paper=.55f*g+.45f*b;
    bool warm=r-g>.018f;
    if(box && g<.78f && (edge>.15f || cool>0)) {
        if(g<.53f)return 44;
        return g<.664f?46:48;
    }
    if(hull>.97f && y>190 && x>12 && cool<.05f && r>g-.01f && (edge>.155f || r-g>.074f)){
        if(edge>.21f && g<.73f)return 48+(phase%3);
        if(r-g>.093f && r-b>.16f)return 12+(int(unit((r-g-.095f)*5.f+d*.11f)*3.9f));
        if(g<.675f)return 49;
        return 76+phase;
    }
    if(cool>.022f || (g>r+.013f && b>r-.09f) || (edge>.205f && g<.725f && r-g<.04f)){
        if(edge>.26f && g>.415f && cool<.19f){
            if(g<.62f)return d<0?44:45;
            return d<0?66:67;
        }
        if(g>.84f)return 72+int(unit(1-(g-.84f)*11+d*.23f)*2.99f);
        if(g>.73f)return (d<-.1f?19:20);
        if(g>.56f)return 21+int(unit((.73f-g)*5.8f+.21f*d)*2.98f);
        if(g>.42f)return 24+int(unit((.56f-g)*7+.22f*d)*2.98f);
        if(g>.30f)return 27+int(unit((.42f-g)*8.3f+.3f*d)*2.98f);
        float value=unit((.305f-g)*7+.15f*d);
        if(cool>.33f && d>.21f)return 70+(d>.38f);
        if(value<.23f && d<-.19f)return 68+(d<-.34f);
        return 30+int(value*6.95f);
    }
    if(r-g>.105f && b<g-.059f && y>184 && (y>291 || x<160 || x>323))
        return 12+int(unit((r-g-.09f)*4.1f+d*.15f)*3.95f);
    if((dark>.232f && r-g<.049f) || (g<.84f && r-b<.066f)){
        if(edge>.26f && g<.71f)return g<.5f?45:46;
        if(g>.69f)return 60+phase;
        return 7+int(unit((dark-.30f)*2.16f+d*.11f)*4.99f);
    }
    if(warm || b<g-.092f) {
        if(paper>.89f)return 56+phase;
        if(paper>.822f)return 52+phase;
        return d<-.28f?1:(d>.18f?2:0);
    }
    if(g>.917f && r-b<.16f)return d<0?16:17;
    if(g>r-.017f && r-b<.125f)return 18;
    if(g<.80f)return 4;
    return g>.89f?52+phase:0;
}
}

// Read the CC0 print into a spatial pigment field once. The average and a
// dark-stroke sample keep narrow woodcut outlines at character resolution.
bool Kanagawa::load(){
    if(!plate.empty()) return true;
    if(source.empty())return false;
    CFURLRef url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)source.c_str(),source.size(),false);
    if(!url)return false;
    CGImageSourceRef file=CGImageSourceCreateWithURL(url,nullptr);CFRelease(url);
    if(!file)return false;
    CGImageRef image=CGImageSourceCreateImageAtIndex(file,0,nullptr);CFRelease(file);
    if(!image)return false;
    constexpr int w=W*2,h=H*2;
    std::vector<unsigned char> bits(w*h*4);
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate(bits.data(),w,h,8,w*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);
    if(!ctx){ CGImageRelease(image);return false; }
    CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
    CGContextRelease(ctx); CGImageRelease(image);
    plate.resize(W*H);
    for(int j=0;j<H;j++)for(int i=0;i<W;i++){
        V mean=0,low=1;
        for(int y=-2;y<4;y++)for(int x=-1;x<3;x++){
            int at=(std::clamp(2*j+y,0,h-1)*w+std::clamp(2*i+x,0,w-1))*4;
            V v=V{float(bits[at]),float(bits[at+1]),float(bits[at+2]),0}*(1/255.f);
            mean+=v;
            if(v.y<low.y)low=v;
        }
        mean*=1/24.f;
        V result=mean+(low-mean)*(.42f*smooth(.05f,.38f,mean.y-low.y));
        result.w=mean.y-low.y;
        plate[j*W+i]=result;
    }
    return true;
}
V Kanagawa::sample(float x,float y) const {
    x=std::clamp(2*x-.5f,2.5f,float(W-3.001));
    if(y<0)y=std::min(-y*.25f,14.f);
    if(y>paperHeight)y=paperHeight-.34f*(y-paperHeight);
    y=std::clamp(2*y-.5f,1.f,float(H-2.001));
    int ix=int(x),iy=int(y);float u=x-ix,v=y-iy;
    const auto p=plate.data()+iy*W+ix;
    return (p[0]*(1-u)+p[1]*u)*(1-v)+(p[W]*(1-u)+p[W+1]*u)*v;
}

void Kanagawa::project(float span,std::vector<Glyph> &frame){
    // Preserve the full uncropped composition. Standard 16:9 displays get
    // continued wave bands at both edges; very wide previews get paper margins.
    width=span;
    const float fit=std::min(1080.f/paperHeight,span/paperWidth);
    constexpr float factors[]={1.22f,1.f,.84f,.72f};
    const float cellH=std::clamp(1.86f*fit,3.5f,5.1f)*factors[std::clamp(level,0,3)];
    const float cellW=.625f*cellH;
    nx=int(ceilf(span/cellW)); ny=int(ceilf(1080/cellH));
    pitch=cellH/fit; origin=300-(nx-1)*.5f*pitch*.625f;
    top=paperHeight*.5f-(ny-1)*.5f*pitch;
    grid.clear(); frame.clear(); grid.reserve(nx*ny); frame.reserve(nx*ny);
    // Non-uniform resolution is fixed at layout time. Four smaller type
    // cells per signature cell keep the cartouche from turning into a block.
    struct Fine {int i,j;};
    std::vector<Fine> fine;
    for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
        const float x=origin+i*pitch*.625f,y=top+j*pitch;
        Cell a={};a.x=x;a.y=y;a.seed=scramble(unsigned(i+9011*j));
        float still=fade(x,0,58,17)*fade(y,0,132,10);
        float fuji=fade(x,343,423,25)*fade(y,229,278,10);
        float active=1-std::max(still,fuji);
        a.breaker=active*smooth(42,174,x)*smooth(456,349,x)*smooth(271,121,y)*smooth(-10,18,y);
        a.lip=smooth(182,303,x)*smooth(407,344,x)*fade(y,60,154,70);
        float weights[]={boatMask(x,y,left), boatMask(x,y,far),boatMask(x,y,front)};
        for(int k=0;k<3;k++)if(weights[k]>a.boat){a.hull=k;a.boat=weights[k];}
        a.boat*=active;
        grid.push_back(a);
        float px=span*.5f+(i+.5f-nx*.5f)*cellW,py=540+(j+.5f-ny*.5f)*cellH;
        if(x>=8 && x<=57 && y>21 && y<132) fine.push_back({i,j});
        frame.push_back({{px,py,cellH,0},{0,0,0,0}});
    }
    layout={unsigned(nx),unsigned(ny),0,0,0,0,cellH};
    if(!fine.empty()){
        auto a=fine.front(),b=fine.back();
        layout.x=a.i; layout.y=a.j; layout.w=b.i-a.i+1; layout.h=b.j-a.j+1;
    }
    for(auto loc:fine){
        size_t k=loc.j*nx+loc.i;
        Cell base=grid[k];auto anchor=frame[k].position;
        for(int n=0;n<4;n++){
            float ox=(n&1)?.25f:-.25f,oy=(n&2)?.25f:-.25f;
            Cell fineCell=base; fineCell.x+=ox*pitch*.625f;fineCell.y+=oy*pitch;
            fineCell.seed=scramble(base.seed+n);
            Glyph letter={{anchor.x+cellW*ox,anchor.y+cellH*oy,.5f*cellH,0},{0,0,0,0}};
            if(n==0){grid[k]=fineCell;frame[k]=letter;}
            else{grid.push_back(fineCell);frame.push_back(letter);}
        }
    }
    spray.resize(grid.size());
    cache.clear(); moving.clear();
    for(unsigned k=0;k<grid.size();++k) {
        auto &c=grid[k];
        c.base=uint8_t(material(c,c.x,c.y));
        if(c.base>=24 && c.base<=36 && c.boat<.15f && c.y>60) {
            const auto flow=guide(c.x,c.y);
            c.weight=flow.amplitude;c.phase=flow.phase;c.rate=flow.rate;
        }
        if(c.boat<.04f)c.boat=0;
        c.splash=c.y>35 && c.y<238 && !(c.x>110 && c.x<246 && c.y<=185) &&
            ((c.x>243 && c.x<453) || (c.x>76 && c.x<211 && c.y>144));
        frame[k].position.w=inks[c.base].glyph;
        frame[k].ink=inks[c.base].rgba;
        if(c.weight>0 || c.boat>0 || c.splash || c.breaker>0) moving.push_back(k);
    }
    if(moving.size()*776 < 64u*1024*1024)cache.resize(776);
}
int Kanagawa::material(const Cell& g,float xx,float yy) const {
    float y=g.y;
    // Extend the sea past the two vertical edges without reflecting any
    // signatures, boats, or Mount Fuji. Keep the print itself undistorted.
    float extension=std::max(-xx,xx-paperWidth);
    const bool port=xx<0;
    float originalY=yy;
    float outside=std::max(extension,std::max(-yy,yy-paperHeight));
    float border=smooth(116,63,outside);
    if(extension>0){
        float direction=(xx<0?-1.f:1.f);
        yy+=extension*(direction>0?.90f:.32f)+3.f*sinf(extension*.056f)*sinf(y*.09f);
        float dx=extension*(direction>0?.48f:.1f);
        if(port && yy>165){
            dx=std::min(12.f,extension*.2f);
            yy=originalY+extension*.53f;
        }
        xx=direction>0?599-dx:1.4f+dx;
    }
    const float noise=random01(g.seed)-.5f;
    V color=sample(xx,yy);
    if(extension>0 && yy<128){
        float keep=smooth(16,0,extension);
        color=color*keep+V{.937f,.859f,.71f,0}*(1-keep);
    }
    if(port && extension>0 && originalY>151){
        // A low swell beyond the print's left edge follows the tangents
        // of the blue bands. No reflection of the title or hull.
        float u=extension;
        float surf=originalY+u*.36f+6*sinf(.069f*u);
        float ramp=smooth(0,18,u)*smooth(151,207,originalY);
        float k1=surf+.005f*sq(u-18);
        float k2=surf+5*sinf(.048f*u+.54f);
        float k3=originalY-24*cosf(.059f*u)-.24f*u;
        V seaInk={.985f,.963f,.861f,0};
        if(k1>205 && k1<266) {
            if(k1<223 || k1>253)seaInk=V{.77f,.85f,.775f,0};
            if((k2>218 && k2<228) || (k2>232 && k2<237) || (k2>244 && k2<255))
                seaInk=V{.12f,.286f,.44f,0};
        }
        if(k3>302){
            float cut=3*sinf(u*.26f)+3*cosf(u*.45f);
            if(k3>331+cut)seaInk=V{.082f,.236f,.399f,0};
            else if(k3>317+cut)seaInk=V{.66f,.814f,.79f,0};
            if(k3>354 && sinf(.177f*k3+.232f*u)>.72f)seaInk=V{.12f,.36f,.56f,0};
        }
        color=color+(seaInk-color)*ramp;
    }
    if(g.y<0 || g.y>paperHeight) border*=smooth(22,0,std::max(-g.y,g.y-paperHeight));
    if(border<1)color=color*border+V{.952f,.871f,.729f,0}*(1-border);
    return tone(color,xx,yy,noise,g.boat);
}
void Kanagawa::setPercent(int value) {
    value=std::clamp(value,0,100);
    if(value==percent) return;
    percent=value;
    // The plate, grid, paths and phase are unchanged. Only cached glyphs
    // depend on the amplitude, and their allocation can be reused.
    for(auto &entry:cache)entry.clear();
}
void Kanagawa::draw(float span,double seconds,std::vector<Glyph> &frame) {
    double time=fmod(seconds,wavePeriod);
    if(time<0)time+=wavePeriod;
    // Two subframes per output frame let half-speed playback retain 24 Hz.
    // The second interval has its own length so key 480 is exactly at 10 s.
    int key=time<=waveKeySecond ? int(round(time*48.)) :
        480+int(round((time-waveKeySecond)*296./(wavePeriod-waveKeySecond)));
    if(key==776) key=0;
    double t=key<480 ? key/48. : waveKeySecond+(key-480)*(wavePeriod-waveKeySecond)/296.;
    drawPhase(span,(t-waveKeySecond)/wavePeriod,frame,key);
}
void Kanagawa::drawPhase(float span,double relativePhase,std::vector<Glyph>& frame,int key){
    if(!load()){frame.clear();return;}
    if(grid.size()!=frame.size() || width!=span) project(span,frame);
    std::vector<uint8_t> *saved=key<0 || cache.empty()?nullptr:&cache[key];
    if(saved && !saved->empty()){
        for(size_t j=0;j<moving.size();++j) {
            const auto &ink=inks[(*saved)[j]];
            auto &cell=frame[moving[j]];
            cell.position.w=ink.glyph; cell.ink=ink.rgba;
        }
        return;
    }
    if(saved)saved->resize(moving.size());
    // A soft packet of pale ink leads; a thinner, darker trail follows.
    // Advection is independent of rocking. The packets still travel when
    // the slider is at zero, and the print is identical at the reference.
    auto travelling=[](float p){
        float z=std::remainder(p,tau);
        float w=z>0?.58f:1.62f;
        return std::max(0.f,1-sq(z/w));
    };
    float q=float(relativePhase*tau);
    float strength=smooth(0,.145f,std::abs(sinf(q*.5f)));
    Motion sea(q);
    float amplitude=.01f*percent;
    std::fill(spray.begin(),spray.end(),0.f);
    constexpr WavePoint fingers[]={{255,135},{278,147},{294,88},{305,125},{314,153},
        {326,160},{341,174},{352,133},{327,110},{167,166},{125,195},{82,185}};
    if(strength>0) for(uint32_t n=0;n<235;n++){
        uint32_t seed=scramble(2026+n);
        float runs=6+(seed%3);
        float f=relativePhase*runs+random01(seed+1); f-=floorf(f);
        auto p=fingers[seed%std::size(fingers)];
        if(p.x>220 && amplitude>0) {
            const Motion release(q-f*tau/runs);
            p=release.forward(p.x,p.y,amplitude);
        }
        float age=f*wavePeriod/runs;
        float x=p.x+7*(random01(seed+2)-.5f)+age*(9+24*random01(seed+3));
        float y=p.y-age*(6+36*random01(seed+4))+24.f*age*age;
        float value=strength*fade(f,.12f,.67f,.25f)*smooth(237,208,y)*(.69f+.77f*random01(seed+5));
        if(value<.13f || (x>125 && x<242 && y<186))continue;
        float sx=(x-origin)/(.625f*pitch),sy=(y-top)/pitch;
        int ix=int(floorf(sx)),iy=int(floorf(sy));
        for(int j=iy;j<=iy+1;j++)for(int i=ix;i<=ix+1;i++)if(i>=0&&i<nx&&j>=0&&j<ny){
            auto &dst=spray[j*nx+i];
            dst=std::max(dst,value*(1-std::abs(sx-i))*(1-std::abs(sy-j)));
        }
    }
    for(size_t j=0;j<moving.size();++j) {
        const unsigned k=moving[j];
        const Cell &g=grid[k];
        int code=g.base;
        const Cell *guideCell=&g;
        if(q!=0 && g.breaker>0 && amplitude>0) {
            float dx=g.x-244-sea.u,dy=g.y-202-sea.v;
            float sx=g.x+amplitude*(g.breaker*((sea.c-1)*dx+sea.s*dy-sea.u)
                       -g.lip*(7*sea.sn+3*sea.second*sinf(g.y*.133f+g.x*.037f)));
            float sy=g.y+amplitude*(g.breaker*(-sea.s*dx+(sea.c-1)*dy-sea.v)
                       -g.lip*(sea.v*.34f+4*sea.sn*cosf(g.x*.074f-g.y*.051f)));
            const int next=material(g,sx,sy);
            auto isSky=[](int c){return (c>=0 && c<=4)||(c>=52 && c<=63);};
            if(!(isSky(g.base) && isSky(next)))code=next;
            // Sample the same moving ink coordinates for the current, keeping
            // the glints attached to their individual ribs during a roll.
            int i1=std::clamp(int(roundf((sx-origin)/(.625f*pitch))),0,nx-1);
            int j1=std::clamp(int(roundf((sy-top)/pitch)),0,ny-1);
            guideCell=&grid[j1*nx+i1];
        }
        if(q!=0 && g.boat>0){
            const auto &boat=boats[g.hull];const auto &offset=sea.decks[g.hull];
            float sx=g.x+g.boat*((g.y-boat.cy)*sea.pitch[g.hull]-offset.x);
            float sy=g.y-g.boat*(offset.y+(g.x-boat.cx)*sea.pitch[g.hull]);
            code=material(g,sx,sy);
        }
        const Cell &stream=*guideCell;
        if(stream.weight>0 && strength>0 && code>=24 && code<=36){
            const float a=stream.phase-stream.rate*q;
            const float pulse=travelling(a)+.48f*travelling(a-2.5f);
            float fine=.5f+.5f*cosf(3*stream.phase-(3*stream.rate+1)*q+.6f);
            float mask=stream.weight*strength*(.94f+.12f*random01(g.seed));
            float v=mask*(.10f+.81f*pulse+.19f*fine);
            if(v>.92f)code=85;
            else if(v>.74f)code=84;
            else if(v>.59f)code=83;
            else if(v>.45f)code=82;
            else if(v>.33f)code=81;
            else if(v>.23f)code=80;
            else if(v>.09f && code>=30)code=30+int((code-30+int(fine*3))%7);
        }
        if(spray[k]>.17f && g.splash){
            float v=spray[k];
            if(g.base>22 && g.base<37) code=v>.45f?42:43;
            else code=v>.72f?41:(v>.4f?40:17);
        }
        if(saved)(*saved)[j]=uint8_t(code);
        frame[k].position.w=inks[code].glyph;
        frame[k].ink=inks[code].rgba;
    }
}
