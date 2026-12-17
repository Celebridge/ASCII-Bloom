#include "Sunrise.hpp"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <array>
#include <cmath>
#include <cstring>

namespace harbour {
namespace {
using RGB=simd_float3;
using Pt=simd_float2;
using Pigment=simd_float4;
constexpr int W=1290,H=1000,rows=202;
constexpr float pitch=1080.f/rows, advance=.625f*pitch, tau=6.28318530718f;
constexpr float sunX=784,sunY=309;
float clamp(float v){return std::clamp(v,0.f,1.f);}
float sq(float x){return x*x;}
float ease(float a,float b,float x){float t=clamp((x-a)/(b-a));return t*t*(3-2*t);}
template<class T> T mix(T a,T b,float u){return a+(b-a)*u;}
RGB rgb(unsigned c){return RGB{float(c>>16),float((c>>8)&255),float(c&255)};}
int pack(RGB c){return (int(c.x+.5f)<<16)|(int(c.y+.5f)<<8)|int(c.z+.5f);}
float luma(RGB a){return simd_dot(a,RGB{.245f,.64f,.115f});}
float hash(int i,int j){
    unsigned x=unsigned(i)*0x79763437u+unsigned(j)*0x9e3779b9u;
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
    return float(x>>8)/16777216.f-.5f;
}
enum { Air, Sea, Fore, Middle, Far, Disc, Signature };
struct Hull {float x,y,w,h,water;};
constexpr Hull boats[]={{614,704,73,57,748},{375,621,71,33,650},{220,560,55,24,584}};
float hull(float x,float y,Hull b) {
    float d=std::max(std::abs(x-b.x)/b.w,std::abs(y-b.y)/b.h);
    return ease(1.32f,.88f,d);
}
Pt rock(int i,float p){
    float a=float(i);
    return Pt{(6.7f-1.6f*a)*sinf((1+i)*p)+(1.5f-.4f*a)*sinf(4*p),
              (2.4f-.6f*a)*sinf((4-i)*p)+.8f*sinf((7+i)*p)};
}
struct Scan {
    std::vector<simd_uchar4> pixels;
    bool read(const std::string& source){
        if(source.empty())return false;
        auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)source.data(),source.size(),false);
        if(!url)return false;
        auto file=CGImageSourceCreateWithURL(url,nullptr);CFRelease(url);
        if(!file)return false;
        auto img=CGImageSourceCreateImageAtIndex(file,0,nullptr);CFRelease(file);
        if(!img)return false;
        pixels.resize(W*H);
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(pixels.data(),W,H,8,W*4,space,kCGBitmapByteOrder32Big|kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(space);
        if(!ctx){CGImageRelease(img);return false;}
        CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
        CGContextDrawImage(ctx,CGRectMake(0,0,W,H),img);
        CGContextRelease(ctx);CGImageRelease(img);
        return true;
    }
    RGB at(float x,float y) const {
        auto c=pixels[std::clamp(int(y),0,H-1)*W+std::clamp(int(x),3,W-6)];
        return RGB{float(c.x),float(c.y),float(c.z)};
    }
    RGB pool(float x,float y) const {
        return (at(x,y)*2+at(x-1.2f,y-1.4f)+at(x+1.2f,y-1.4f)+at(x-1.2f,y+1.4f)+at(x+1.2f,y+1.4f))/6;
    }
    // Continue short horizontal strokes and banks of mist beyond the canvas.
    // Each band borrows pigment at a different depth, excluding the signature.
    // The three boats, sun, cranes and original aspect ratio stay untouched.
    RGB sample(float x,float y) const {
        float side=x<W*.5f?1.f:-1.f;
        float margin=side>0?x:W-x;
        if(margin>=22 && y>2 && y<H-3)return pool(x,y);
        float d=std::max(0.f,22-margin);
        float f=ease(0,80,d);
        float k=y*.022f+side;
        float q=sin(.018f*d+k)*12+sin(.036f*d-k*2)*6;
        float sy=y+f*(q+7*sinf(y*.12f+.027f*d));
        if(side>0 && y>900)sy=mix(sy,885+30*sinf(.021f*d+.016f*y),ease(900,947,y)*ease(0,28,d));
        float sx=22+d*(.34f+.12f*sinf(k+d*.011f))+q*f;
        sx=std::min(132.f, std::max(7.f,sx));
        auto inward=[&](float u,float v){return pool(side>0?u:W-u,v);};
        RGB c=inward(sx,sy);
        c=mix(c,inward(72+52*sinf(.018f*d+.034f*y),sy+22*sinf(.055f*d+k)),f*.48f);
        c=mix(pool(x,y),c,ease(0,23,d));
        float off=std::max(-y,y-H+1);
        if(off>0)c=mix(c,RGB{148,147,137},ease(0,170,off));
        return c;
    }
};
RGB palette(float t,const std::array<unsigned,7>& stops){
    float q=6*clamp(t);int i=std::min(5,int(q));
    return mix(rgb(stops[i]),rgb(stops[i+1]),q-i);
}
// The scan has a narrow midtone range. Separate
// red/blue and value before mapping to the two inks of a fixed-width letter.
Pigment pigment(RGB c,float x,float y,float relief){
    constexpr std::array<unsigned,7> blue={0x0f2034,0x1b374a,0x345a70,0x678c9f,0x9bbcc4,0xc2d9d8,0xf4e7cf};
    constexpr std::array<unsigned,7> warm={0x24273b,0x513e4a,0x865f60,0xbc8371,0xe6ad8d,0xffcca1,0xffedd0};
    constexpr std::array<unsigned,7> jade={0x111c2b,0x20394a,0x315664,0x568788,0x92b8ad,0xc5d0b4,0xfcdfb5};
    float v=luma(c), depth=ease(446,610,y);
    float warmth=c.x-.65f*c.y-.35f*c.z;
    float mist=ease(402,90,y);
    float t=.571f+(v-129)*.0082f+relief*.0043f+.05f*mist;
    if(t<.22f)t=.22f+(t-.22f)*.57f;
    float peach=ease(-3,38,warmth)*(.86f-.56f*depth);
    float green=ease(0,21,c.y-c.z)*(.45f+.43f*depth);
    RGB base=mix(mix(palette(t,blue),palette(t,jade),green),palette(t,warm),peach);
    float dx=x-sunX,dy=y-sunY;
    float rad=dx*dx+dy*dy;
    float glow=expf(-rad/(109*109));
    base=mix(base,rgb(0xffcb98),glow*.30f);
    float reach=ease(492,532,y)*ease(95,43,std::abs(x-781));
    float reflection=reach*ease(17,69,c.x-c.y);
    base=mix(base,rgb(0xffb675),.12f*expf(-sq((x-779)/86))*depth);
    return Pigment{base.x,base.y,base.z,reflection};
}
constexpr const char *alphabet[]={
    ".,:'\x60~^-;!ir+vstxauo2358wMB%#&@$",
    ".:,'-=~_+*;!rvscxzuonm3w8AXH%#@$",
    ".,:;!|il/\\+vtsrxuyokoU24wW88#&@$",
    ".,:\x60'~-=+*/\\()rsvoxuk6578MNH%#@$"
};
constexpr unsigned len=32;
static_assert(std::char_traits<char>::length(alphabet[0])>=len && std::char_traits<char>::length(alphabet[1])>=len &&
              std::char_traits<char>::length(alphabet[2])>=len && std::char_traits<char>::length(alphabet[3])>=len);
void mark(Glyph &g,RGB mid,float heat,float noise,int direction){
    mid=simd_clamp(mid,RGB{11,17,27},RGB{250,236,218});
    float l=luma(mid);
    // Dense dark marks in the hulls. Horizontal punctuation breaks into
    // letters where a wave turns its face towards the light.
    float level=clamp((209.f-l)*.0054f+noise);
    int symbol=std::clamp(int(level*31+.5f),0,31);
    float contrast=std::min(99.f,39.f+.39f*l);
    RGB paper=simd_max(mid-contrast*.255f,RGB{6,12,22});
    RGB ink=simd_min(mid+contrast*.83f+RGB{3,4,7},RGB{255,251,239});
    if(heat>.005f){
        float h=clamp(heat);
        RGB flame=mix(rgb(0xf85e32),rgb(0xff481d),ease(.6f,1,h));
        paper=mix(paper,flame,h);
        ink=mix(ink,rgb(0xffdb80),h);
        direction=3;
        symbol=std::clamp(int(6+23*h+noise*30),0,31);
    }
    g.ink={ink.x/255,ink.y/255,ink.z/255,float(pack(paper))};
    g.position.w=float(alphabet[direction][symbol]-32);
}
}

bool Sunrise::project(float span){
    Scan plate;
    if(!plate.read(source))return false;
    width=span;
    scale=std::min(1080.f/H,std::max(.73f,span/W));
    cols=std::max(3,int(ceilf(span/advance))|1);
    cells.resize(cols*rows);frame.resize(cells.size()); disc.clear();
    static const water::Spectrum waves;
    sea.clear(); sea.reserve(cols*(rows/2+5));
    for(int j=0;j<rows;++j)for(int i=0;i<cols;++i){
        int n=j*cols+i;
        auto &a=cells[n];
        float px=(i-cols/2)*advance, py=(j+.5f)*pitch;
        frame[n].position={span*.5f+px,py,pitch,0};
        float x=W*.5f+px/scale,y=H*.5f+(py-540)/scale;
        auto c=plate.sample(x,y);
        float l=luma(c);
        float gx=luma(plate.sample(x+4,y))-luma(plate.sample(x-4,y));
        float gy=luma(plate.sample(x,y+5))-luma(plate.sample(x,y-5));
        float mean=luma(plate.sample(x-13,y)+plate.sample(x+13,y)+plate.sample(x,y-12)+plate.sample(x,y+12))*.25f;
        a.point={x,y};
        a.pigment=pigment(c,x,y,l-mean);
        a.zone=y>492?Sea:Air;
        a.strength=ease(472,624,y);
        if(x>8 && x<340 && y>923 && y<972)a.zone=Signature;
        for(int k=0;k<3;k++){
            float f=hull(x,y,boats[k]);
            if(f>0){a.zone=Fore+k;a.strength=f;}
        }
        if(sq(x-sunX)+sq(y-sunY)<sq(52.f)){
            a.zone=Disc;
            float dx=x-sunX,dy=y-sunY;
            float r=sqrtf(dx*dx+dy*dy);
            float rx=dx*32.f/std::max(r,1.f),ry=dy*32.f/std::max(r,1.f);
            auto sky=plate.pool(sunX+rx,sunY+ry);
            auto under=pigment(sky,sunX+dx,sunY+dy,0);
            RGB haze=mix(RGB{under.x,under.y,under.z},RGB{a.pigment.x,a.pigment.y,a.pigment.z},ease(23,29,r));
            disc.push_back({unsigned(n),dx,dy,haze});
        }
        if(a.zone==Air)a.strength=ease(50,106,std::hypot(x-sunX,y-sunY))*ease(494,364,y);
        a.direction=a.zone==Sea?1:std::abs(gx)>1.65f*std::abs(gy)?2:0;
        a.ink=hash(i,j)*.070f;
        if(a.zone==Sea)sea.push_back(waves.project(x,y,pitch/scale));
        a.swell=.009f*x-.049f*y+1.05f*sinf(x*.009f+.02f*y);
        a.fog=.0071f*x+.014f*y+1.8f*sinf(x*.005f-y*.018f);
    }
    return true;
}

const std::vector<Glyph>& Sunrise::draw(float span,double seconds,Morning event){
    if(span<=0 || !std::isfinite(span) || source.empty())return frame;
    if(width!=span && !project(span))return frame;
    double phase=std::remainder(seconds-waveKeySecond,wavePeriod)/wavePeriod;
    float q=std::abs(phase)<1e-7?0:float(phase)*tau;
    Pt shift[3]={rock(0,q),rock(1,q),rock(2,q)};
    float tilt=.018f*sinf(4*q);
    const water::Clock tide(q);
    size_t wet=0;
    // The oar leaves three short-lived wakes. A disturbed patch spreads and
    // disappears before the next stroke, with a different centre each time.
    float stroke=3.f*float(phase); if(stroke<0)stroke+=3;
    int pull=std::min(2,int(stroke));
    float age=stroke-pull;
    float wake=ease(.015f,.12f,age)*ease(.94f,.21f,age);
    float radius=13+190*age;
    auto drift=[](float x,float p){return sinf(x-p)-sinf(x);};
    float oar=5.0f*sinf(3*q)+1.3f*sinf(6*q);
    float mx=scale/advance,my=scale/pitch;
    auto sample=[&](int i,int j,float dx,float dy){
        float u=std::clamp(i+dx*mx,0.f,float(cols-1));
        float v=std::clamp(j+dy*my,0.f,float(rows-1));
        int x=std::min(cols-2,int(u)),y=std::min(rows-2,int(v));
        const Cell *p=&cells[y*cols+x];u-=x;v-=y;
        return mix(mix(p[0].pigment,p[1].pigment,u),mix(p[cols].pigment,p[cols+1].pigment,u),v);
    };
    for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
        int k=j*cols+i;
        const Cell &a=cells[k];
        float x=a.point.x,y=a.point.y;
        Pigment dye=a.pigment;
        float pale=0, ripple=0;
        float grain=a.ink;
        if(a.zone==Disc)continue;
        if(a.zone==Air){
            // A veil travels in front of the rigging, which stays put.
            float haze=drift(a.fog,q)+.38f*drift(a.swell*.52f,2*q);
            float strength=ease(12,155,y);
            haze*=a.strength;
            float cloud=ease(392,160,y)*a.strength;
            auto upwind=sample(i,j,-cloud*(6*drift(a.fog+.2f,q)+5*sinf(q)),cloud*2*haze);
            dye=mix(dye,upwind,.42f*cloud);
            pale=haze*(6+6*strength);
            grain+=.027f*haze;
        }else if(a.zone==Sea){
            float depth=a.strength;
            const auto &spot=sea[wet++];
            const auto delta=spot.change(tide);
            const auto slope=spot.origin+delta;
            // Redistribute pigment amongst neighbours. The letter centres never move.
            float dx=depth*(7.6f*delta.x+3.2f*delta.z);
            float dy=depth*(2.30f*delta.y+1.12f*delta.w);
            if(y>747 && y<850 && x>480 && x<730){
                float f=ease(125,49,std::abs(x-607))*ease(847,754,y);
                dx+=f*(2.8f*delta.z-shift[0].x); dy-=f*shift[0].y;
            }
            dye=mix(dye,sample(i,j,dx,dy),.83f*depth);
            float field=depth*(.91f*delta.w-.40f*delta.z+.21f*delta.y);
            ripple=field*(5.9f+4.2f*ease(610,981,y));
            grain+=field*.054f;
            // A small facet flashes when its slope faces the sun. Keep the
            // broken orange strokes as a guide, never a uniform strip of light.
            if(std::abs(x-777)<110 && y<995){
                float path=ease(88,14,std::abs(x-777))*ease(502,560,y)*ease(995,890,y);
                auto shine=[&](Pigment face){
                    float a=(face.z-(x-777)*.012f)*1.77f;
                    float b=(face.w-.31f-.0013f*(y-702))*1.36f;
                    return 1.f/sq(1.f+.68f*(a*a+b*b));
                };
                float light=shine(slope)-shine(spot.origin);
                dye.w=clamp(dye.w*(1+.16f*field)+path*.41f*light);
            }
            if(wake>0 && x>300 && x<775 && y>640 && y<823){
                constexpr Pt oars[]={{537,732},{541,730},{531,735}};
                float r=std::hypot(x-oars[pull].x+age*14,(y-oars[pull].y)*2.65f);
                float dist=r-radius;
                float packet=wake*ease(53,12,std::abs(dist))*cosf(.15f*dist);
                ripple+=13*packet; grain+=.065f*packet;
            }
        }else if(a.zone>=Fore && a.zone<=Far){
            int b=a.zone-Fore;
            float dx=-shift[b].x,dy=-shift[b].y-tilt*(x-boats[b].x);
            if(!b){
                // Keep the feet planted as the boatman shifts his weight.
                dx+=oar*ease(706,652,y)*ease(620,603,x);
                dx+=oar*2.f*ease(687,715,y)*ease(583,563,x);
            }
            dye=mix(dye,sample(i,j,dx,dy),a.strength);
        }
        RGB tone={dye.x,dye.y,dye.z};
        tone+=RGB{.91f,1.f,1.04f}*(pale+ripple);
        float mist=event.mist*ease(970,370,y);
        tone=mix(tone,rgb(0xc5d1d4),mist*.53f);
        mark(frame[k],tone,dye.w*(1-.48f*mist),grain,a.direction);
    }
    visitor(event);
    return frame;
}

void Sunrise::visitor(Morning morning){
    // A line of type woven into the water with its two unmodified inks.
    constexpr char question[]="Which one of us is dreaming?";
    int col=cols/2+int(316*scale/advance),row=int((540+324*scale)/pitch);
    if(col+int(sizeof(question))<cols){
        for(size_t n=0;n<sizeof(question)-1;n++)
            frame[row*cols+col+n].position.w=float(question[n]-32);
    }
    float f=morning.reveal;
    for(const SolarCell &s:disc){
        float dx=s.x,dy=s.y;
        float radius=sqrtf(dx*dx+dy*dy);
        auto &g=frame[s.index];
        const auto &cell=cells[s.index];
        float grain=hash(int(dx*2),int(dy*2));
        float d=20.5f-radius+.86f*grain;
        float gold=0,rim=0;
        if(f>0){
            // The thorax is pinned to the centre of the sun. Only the
            // projected span and the tips of the two forewings breathe.
            float u=std::abs(dx)/(.814f+.186f*morning.wing);
            float v=dy+(.5f-morning.wing)*3.6f*sq(u/39);
            float t=clamp(u/39);
            float top=-2-30*std::pow(std::max(0.f,sinf(1.65f*t)),.82f)+2*ease(.73f,1,t);
            float bottom=4+4*sinf(4*t)-12*t-14*ease(.75f,1,t);
            float fore=std::min({v-top,bottom-v,(39-u)*1.9f,u-1});
            float hind=12.7f*(1-sqrtf(sq((u-14.7f)/13.8f)+sq((v-11.6f-.17f*(u-14))/15.4f)));
            hind+=ease(12,26,v)*1.3f*cosf(u*1.11f);
            float body=2.3f*(1-sqrtf(sq(u/2.45f)+sq((v-1)/17.5f)));
            float feeler=(v< -10 && v> -24)?1.04f-std::abs(u-.56f*(-v-10)): -20.f;
            float contour=std::max({fore,hind,body,feeler});
            d=mix(d,contour,f);
            gold=f*(.27f*ease(31,4,u)+.80f*ease(3.0f,.8f,std::abs(v+.62f*u))+
                     .9f*ease(3.9f,1.5f,std::hypot(u-29,v+21)));
            rim=f*(.50f*ease(3.4f,.35f,std::max(fore,hind))+.28f*ease(3.f,1.f,u));
        }
        float paint=ease(-2.35f,2.35f,d)*(1-.32f*morning.mist);
        auto haze=mix(s.haze,rgb(0xc5d1d4),.53f*morning.mist);
        mark(g,haze,0,cell.ink+.016f*grain,cell.direction);
        if(paint<=0)continue;
        RGB sun=mix(rgb(0xff5124),rgb(0xff8a28),.18f+.24f*grain+.27f*ease(21,6,radius));
        sun=mix(sun,rgb(0xb32e19),clamp(rim));
        sun=mix(sun,rgb(0xffaf3d),clamp(gold));
        RGB bg=mix(rgb(int(g.ink.w)),sun,paint);
        RGB ink=mix(RGB{g.ink.x,g.ink.y,g.ink.z}*255,rgb(0xffec9a),paint);
        g.ink={ink.x/255,ink.y/255,ink.z/255,float(pack(bg))};
        int k=std::clamp(int(14+grain*11+10*gold-6*rim+2*sinf(.53f*dy)),0,31);
        if(paint>.3f)g.position.w=alphabet[3][k]-32;
    }
}
}
