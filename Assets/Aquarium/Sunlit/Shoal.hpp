#pragma once
#include "Aquarium/Tank.hpp"
#include <vector>

namespace sunbank {
namespace detail {
using aquarium::clip;
using aquarium::fade;
using aquarium::mix;
using aquarium::sq;
using aquarium::tau;
using aquarium::code;
using aquarium::Plants;

struct Colour {
    double r, g, b;
    Colour operator*(double light) const { return {r*light, g*light, b*light}; }
};

inline Colour blend(Colour a, Colour b, double k) {
    return {mix(a.r,b.r,k), mix(a.g,b.g,k), mix(a.b,b.b,k)};
}

inline uint8_t byte(double n) { return uint8_t(clip(n,0,255)+.5); }

inline double randomAt(uint32_t a) {
    return (aquarium::hash32(a)&0xffffffu)/16777216.;
}

struct Random {
    uint32_t state;
    double operator()() { return randomAt(++state); }
    double range(double a,double b) { return mix(a,b,(*this)()); }
    double bell() { return (*this)()+(*this)()+(*this)()-1.5; }
};

inline double noise(double x,double z,uint32_t seed=0) {
    const int a=int(std::floor(x)), b=int(std::floor(z));
    const uint32_t n=uint32_t(a)*73856093u+uint32_t(b)*19349663u+seed;
    const double s=fade(0,1,x-a), t=fade(0,1,z-b);
    return 2*mix(mix(randomAt(n),randomAt(n+73856093u),s),
                 mix(randomAt(n+19349663u),randomAt(n+93105756u),s),t)-1;
}

// The banks cradle a shallow, winding run. x and z are in streambed units.
inline double channelX(double z) {
    return -.25+.79*std::sin(.71*(z-2.0))+.045*(z-5.0);
}

inline double bedHeight(double x,double z) {
    const double banks=x-channelX(z);
    const double left=std::exp(-sq((banks+1.55+.058*z)/(1.05+.081*z)));
    const double right=std::exp(-sq((banks-1.82-.083*z)/(1.09+.067*z)));
    const double terrace=.58*std::exp(-sq((x+4.8)/2.26)-sq((z-10.67)/2.47))
                        +.54*std::exp(-sq((x-4.6)/2.36)-sq((z-9.85)/2.11));
    return .057+(.293+.052*std::sin(z*1.85))*left+(.274+.077*std::cos(z*1.42))*right+terrace
          +.067*noise(x*1.15,z*.83,761)+.027*noise(x*2.77,z*1.68,5572);
}

constexpr double horizon=.440, focal=.960, eye=1.188;
constexpr double aspect=aquarium::ar;
inline double screenX(double x,double z) { return .5+(focal/aspect)*x/z; }
inline double screenY(double x,double z) { return horizon+focal*(eye-bedHeight(x,z))/z; }

inline double worldDepth(double z) { return clip(.55-1.085*std::log(z/1.80),-1.09,.57); }
inline int8_t encodeDepth(double d) { return int8_t(std::lround(100*clip(d,-1.26,1.26))); }
inline double clarity(double z) { return std::exp(-.092*std::max(0.,z-1.88))*fade(23,12,z); }

inline Colour water(double x,double y) {
    const auto sky=blend({94,200,206},{51,163,194},fade(.03,.60,y));
    const auto lower=blend(sky,{84,181,190},fade(.43,.80,y)*.54);
    const double opening=std::exp(-sq((x-.41-.17*y)/.38));
    const double drift=noise(3.9*x+.48*y,2.6*y,1788);
    return {lower.r+opening*16+5.2*drift,lower.g+opening*12+3.7*drift,lower.b+opening*8+2.8*drift};
}

struct Rock {
    double x,z,wide,tall,reach,tilt;
    unsigned palette;
    uint32_t seed;
};

// Groups of exposed siblings, left and right of the channel, with buried
// fragments further downstream. The nearest group continues off the edge.
constexpr Rock shelves[] = {
    {-5.92,11.14,1.21,.46,.92,-.09,5,911}, {-3.21,10.64,.48,.20,.51,.21,3,1731},
    {5.83,10.63,1.22,.49,.89,-.12,3,221}, {4.17,9.90,.65,.27,.49,.09,5,1982},
    {-3.02,8.44,.64,.31,.45,-.18,3,81}, {-1.62,8.18,.37,.18,.26,.12,4,13},
    {2.99,7.63,.59,.28,.44,.21,4,88}, {3.53,7.31,.46,.21,.36,-.06,1,173},
    {-3.62,6.12,.80,.34,.42,-.13,2,873}, {-2.78,5.84,.49,.21,.43,.12,4,744},
    {.37,6.50,.50,.20,.39,-.14,0,76}, {.84,6.75,.25,.09,.20,.18,1,77},
    {2.70,5.44,.61,.32,.44,.07,3,659}, {3.32,5.14,.68,.31,.49,-.22,2,671},
    {-2.09,4.50,.60,.25,.41,-.12,0,861}, {-2.76,4.57,.54,.33,.42,.24,5,863},
    {2.27,4.18,.67,.35,.47,.10,2,455}, {1.74,4.32,.40,.23,.26,-.20,1,461},
    {2.98,4.30,.52,.29,.38,-.22,3,460}, {2.56,3.82,.42,.17,.31,.13,1,301},
    {-1.58,3.46,.69,.47,.49,-.17,3,68}, {-2.08,3.38,.44,.25,.31,.13,5,81},
    {-1.16,3.20,.44,.24,.39,.20,0,17}, {-.80,3.40,.25,.17,.23,-.08,2,871},
    {1.49,3.26,.28,.13,.20,-.05,4,53}, {1.98,3.18,.46,.19,.36,.08,0,59},
    {2.65,3.22,.44,.24,.40,-.12,2,23}, {-1.89,2.54,.39,.23,.32,-.13,1,43},
    {-1.47,2.33,.44,.24,.29,.16,4,612}, {-1.66,2.11,.46,.26,.35,-.09,3,608},
    {1.65,2.14,.59,.25,.46,-.16,0,86}, {1.32,2.28,.31,.16,.25,.18,3,631},
    {.99,2.24,.17,.115,.15,.22,5,927}, {1.11,1.89,.28,.16,.24,.19,2,651}
};

constexpr Colour stoneColours[] = {
    {199,186,153}, {180,147,123}, {205,192,156}, {155,181,167}, {177,164,160}, {137,166,175}
};

struct Bank {
    int w,h;
    aquarium::Site* cells;
    Plants& plants;
    std::vector<float> floorZ;

    void coat(int k,Colour colour,char mark,int8_t depth,uint8_t tag,double opacity=1.) {
        auto& cell=cells[k];
        if(opacity<1.)colour=blend({double(cell.r),double(cell.g),double(cell.b)},colour,opacity);
        cell.r=byte(colour.r);cell.g=byte(colour.g);cell.b=byte(colour.b);
        if(opacity>.48){cell.glyph=code(mark);cell.depth=depth;cell.tag=tag;}
    }

    void shade(int k,double d) {
        auto& c=cells[k];
        c.r=byte(mix(c.r,96.,d*.58));c.g=byte(mix(c.g,126.,d*.50));c.b=byte(mix(c.b,113.,d*.46));
    }

    void sand(int i,int j,double z) {
        const int k=j*w+i;
        const double u=(i+.5)/w, v=(j+.5)/h;
        const double x=(u-.5)*aspect*z/focal;
        const double bright=std::exp(-sq((x-channelX(z))/.99));
        const double run=noise(1.05*x,.88*z,1662);
        const double dim=noise(x*3.58+.48*run,z*2.91,9371);
        const double grit=noise(x*24.1+1.1*run,z*18.6,6611);
        const double grain=randomAt(uint32_t(k)+19423);
        const double salt=randomAt(101901+uint32_t(k)*3571);
        const double slope=(bedHeight(x-.19,z+.14)-bedHeight(x+.19,z-.14))*1.65;
        const double wavelength=4.75;
        const double grainWarp=.39*run+.121*dim+.30*std::sin(2.31*x+.57*z);
        const double phase=tau*(wavelength*z+.69*x+grainWarp);
        const double scale=fade(.39,.071,wavelength*z*z/(eye*focal*h));
        const double scallop=std::cos(phase);
        const double wash=fade(-.83,.37,noise(x*3.75,z*3.14,1193))*.83+.17;
        const double ridge=scale*(.031*scallop+.089*fade(.64,.99,scallop)-.014)*wash;
        const double lee=scale*fade(.22,.96,-std::sin(phase))*fade(-.58,.48,scallop)*wash;
        const double texture=1.002+.044*run+.019*dim+.015*grit+.016*(grain-.5)+ridge+.71*slope-.037*lee;
        const double mineral=fade(.29,.82,grit+.36*dim);
        const auto sandpigment=blend(blend({191,181,140},{246,229,183},.49+.44*bright),
                                       {211,190,154},mineral*.30);
        auto pigment=sandpigment*texture;
        const double distance=clarity(z);
        char mark=' ';
        if(grain<(.47+.18*scale)*fade(.08,.60,distance)){
            if(scallop>.54&&scale>.25&&salt<.52&&wash>.41)mark=salt<.20?'~':'-';
            else mark=salt<.44?'.':salt<.64?',':salt<.71?'\'':salt<.87?':':salt<.93?';':'-';
            pigment=pigment*(mark=='.'||mark=='\''?.95:.89);
        }
        if(grain>.993&&distance>.50){
            mark=salt>.22?'o':'.';
            pigment=blend(pigment,{135,123,91},.40+salt*.17);
        }else if(salt>.952&&distance>.34&&mineral>.24){
            mark=grain>.43?'*':'+';
            pigment=blend(pigment,{245,228,186},.58);
        }
        const auto veil=blend(water(u,v),{96,173,174},fade(2.8,8.4,z)*fade(22.95,11.6,z)*.72);
        const auto tint=blend(veil,pigment,distance);
        // In the distance the surface dissolves into the same water pigment.
        // Mix the material on the character grid there as well, so a moving
        // bright band cannot reveal a hard boundary at the far clip plane.
        const bool bottom=fade(22.5,14.7,z)>salt;
        coat(k,tint,mark,bottom?encodeDepth(worldDepth(z)):-127,bottom?3:0);
        floorZ[k]=float(z);
    }

    void base() {
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            const int k=j*w+i;
            const double x=(i+.5)/w,y=(j+.5)/h;
            const auto c=water(x,y);
            const double d=noise(7.9*x+1.8*y,16.4*y,6521);
            const double s=randomAt(uint32_t(k)+52664);
            const bool mote=y>.159&&d>.20&&s>.987;
            coat(k,c*(1.+(mote?.037:0.)),mote?(s>.993?'\'':'.'):' ',-127,0);
        }
        for(int i=0;i<w;i++){
            const double u=(i+.5)/w;
            const double ray=(u-.5)*aspect/focal;
            double z=22.95, lastY=screenY(ray*z,z);
            for(int n=0;n<82;n++){
                const double near=z*.966;
                const double at=screenY(ray*near,near);
                const double low=std::min(lastY,at), high=std::max(lastY,at);
                const int start=std::max(0,int(std::ceil(low*h-.5)));
                const int end=std::min(h,int(std::ceil(high*h-.5)));
                for(int j=start;j<end;j++){
                    const double f=clip(((j+.5)/h-lastY)/(at-lastY));
                    sand(i,j,mix(z,near,f));
                }
                lastY=at;z=near;
            }
        }
    }

    void rockShade(const Rock& rock) {
        const double y=screenY(rock.x,rock.z)+.007/rock.z;
        const double rx=focal*rock.wide/aspect/rock.z;
        const double ry=focal*(rock.reach*.37+.075)/rock.z;
        const double x=screenX(rock.x,rock.z)+.31*rx;
        const int start=std::max(0,int((x-rx*1.49)*w));
        const int end=std::min(w,int(std::ceil((x+rx*1.49)*w)));
        const int top=std::max(0,int((y-ry*1.49)*h));
        const int bottom=std::min(h,int(std::ceil((y+ry*1.49)*h)));
        for(int j=top;j<bottom;j++)for(int i=start;i<end;i++){
            const int k=j*w+i;
            if(cells[k].tag!=3)continue;
            const double a=((i+.5)/w-x)/rx,b=((j+.5)/h-y)/ry;
            const double in=1.-.55*sq(a)-.70*sq(b-.13*a);
            if(in>0)shade(k,clarity(rock.z)*in*in*.56);
        }
    }

    void rock(const Rock& r,bool gravel) {
        const double size=focal/r.z;
        const double rx=size*r.wide/aspect, ry=size*(r.tall*.46+r.reach*.24);
        const double x=screenX(r.x,r.z), anchor=screenY(r.x,r.z);
        const double y=anchor-size*r.tall*.40;
        const double sn=std::sin(r.tilt), cs=std::cos(r.tilt);
        const int start=std::max(0,int((x-rx*1.46)*w));
        const int end=std::min(w,int(std::ceil((x+rx*1.46)*w)));
        const int top=std::max(0,int((y-ry*1.48)*h));
        const int bottom=std::min(h,int(std::ceil((y+ry*1.47)*h)));
        const double s=(r.seed%719)*.32;
        const double distance=clarity(r.z)*mix(.64,1.,fade(11.8,4.5,r.z));
        const bool quartz=!gravel&&(r.seed==68||r.seed==86||r.seed==455||r.seed==631);
        const bool seam=!gravel&&r.seed%5!=0;
        const double tilt=-.58+1.06*randomAt(r.seed+1);
        const double veinOffset=.90*(randomAt(r.seed+372)-.5);
        const double veinWidth=.012+(quartz?.049:.024)*randomAt(r.seed+3694)+(quartz?.023:0.);
        const bool altered=r.palette==3||r.palette==5;
        for(int j=top;j<bottom;j++)for(int i=start;i<end;i++){
            const int k=j*w+i;
            const double u=(i+.5)/w,v=(j+.5)/h;
            const double a=(u-x)*aspect/size,b=(v-y)/size;
            const double px=(a*cs+b*sn)/r.wide, py=(-a*sn+b*cs)/(ry/size);
            const double broad=noise(px*1.67+s,py*1.63-s,1845);
            const double medium=noise(px*5.1+s,py*5.9-s,7441);
            const double split=noise(11.1*px-s+medium*.34,py*10.8+s,6613);
            const double grain=randomAt(uint32_t(k)+r.seed*4321u);
            const double shoulder=px+.091*py;
            const double box=.22+.42*randomAt(r.seed+839);
            const double radial=mix(sq(shoulder)+sq(py),std::hypot(sq(shoulder),sq(py)),box)
                               +.36*broad+.070*medium+.013*split;
            if(radial>1.08)continue;
            const double nz=std::sqrt(std::max(0.,1.-radial));
            const double z=r.z-r.reach*nz*.89+.065*r.reach*py;
            const auto depth=encodeDepth(worldDepth(z));
            if(cells[k].depth>depth)continue;
            if(gravel&&(cells[k].tag!=3||std::abs(floorZ[k]-float(r.z))>float(r.reach*1.70+.18)))continue;
            const double face=clip(.57*nz-.48*px-.66*py+.22*medium+.055*split);
            const double skirt=fade(.39,1.04,py)*(.72+.28*broad);
            const double strength=.665+.49*face-.14*skirt+.115*broad+.058*medium+.020*split;
            const double layer=py+tilt*px+.18*broad+.038*medium;
            const double line=std::exp(-std::abs(layer-veinOffset)/(veinWidth+.014*nz));
            const double crack=std::exp(-std::abs(layer+.27+.08*split)/.019)*fade(.09,.41,medium+.11);
            const double interruption=quartz?.83+.17*split:.51+.43*fade(-.54,.38,medium);
            const double mica=seam?line*interruption*fade(12.2,4.2,r.z):0.;
            const double smallVein=seam?.32*std::exp(-std::abs(layer-veinOffset-.115+.06*medium)/.022):0.;
            const double patina=altered?fade(.17,.73,broad+.41*medium+.43*py)*.57:0.;
            const double freckles=fade(.32,.83,split+.55*broad+.23*medium);
            auto c=blend(stoneColours[r.palette],{129,161,91},patina);
            c=blend(c,{235,214,176},.63*mica+smallVein);
            c=c*(strength-.16*crack+.23*mica+.058*freckles+.012*(grain-.5));
            const double lip=fade(.74,1.04,radial)*fade(.20,.77,-.54*px-.62*py+.45*face);
            c=blend(c,{207,195,157},lip*.28);
            const auto mist=blend(water(u,v),{96,172,177},fade(4.2,12.0,r.z)*.58);
            const auto pigment=blend(mist,c,distance);
            constexpr char warm[]=" .,:,;~ov+ox%#O";
            constexpr char cool[]=" .,:;:/r+cvx%O#";
            const double value=clip(.067+.49*face+.27*grain+.079*medium-.11*skirt+.13*freckles);
            char mark=(altered?cool:warm)[int(value*14)];
            if(seam&&mica>.38)mark=std::abs(tilt)<.26?(grain>.41?'-':'.'):
                                                   (tilt<0?'\\':'/');
            if(crack>.25&&grain<.67)mark=tilt<-.26?'\\':tilt>.26?'/':'_';
            if(gravel&&w*rx<2.0)mark=grain<.33?'.':grain<.73?'o':':';
            if(grain>fade(.12,.73,distance))mark=grain<.76?'.':' ';
            if(distance<.30&&grain>.51)mark=' ';
            const double opacity=clip((1.085-radial)*std::max(4.,rx*w*.38));
            coat(k,pigment,mark,gravel?cells[k].depth:depth,gravel?3:1,opacity);
        }
    }

    void gravel() {
        Random rng{58671};
        std::vector<Rock> deposits;
        const auto lay=[&](double x,double z,double radius){
            if(z<1.61||z>12)return;
            const auto u=screenX(x,z),v=screenY(x,z);
            if(u<-.02||u>1.02||v<.49||v>1.03)return;
            const auto tint=unsigned(rng()*6);
            deposits.push_back({x,z,radius,radius*rng.range(.30,.81),radius*rng.range(.38,.99),
                                rng.range(-.42,.42),tint,rng.state});
        };
        // Gravel collects upstream of the shoals; each short tongue thins
        // into occasional individual pebbles along the channel.
        for(const auto& source:shelves){
            const double length=.48+source.wide*.89;
            for(int i=0;i<34;i++){
                const double u=rng(),v=rng.bell();
                const double x=source.x+source.wide*.33-u*length;
                const double z=source.z+v*(.21+.24*u)+.17*source.reach-.26*u;
                const double radius=.018+(.043+.057*(1-u))*std::pow(rng(),2.65);
                lay(x,z,radius);
            }
        }
        for(int i=0;i<510;i++){
            const double z=1.82+std::pow(rng(),1.83)*8.1;
            const double x=(rng()-.50)*aspect*z/focal;
            const double d=noise(x*1.39,z*3.03,9319);
            if(rng()<.29+.37*d)lay(x,z,.019+.11*std::pow(rng(),3.77));
        }
        constexpr double bars[][5]={{-.62,2.06,.42,.22,.071},{.82,2.65,.44,.24,.068},
                                     {-.41,3.49,.46,.38,.083},{.74,4.91,.70,.46,.095}};
        for(const auto& bar:bars)for(int i=0;i<31;i++){
            const double x=rng.bell(),z=rng.bell();
            lay(bar[0]+bar[2]*x,bar[1]+bar[3]*(z+.54*x),.015+bar[4]*std::pow(rng(),2.6));
        }
        std::sort(deposits.begin(),deposits.end(),[](const auto& a,const auto& b){return a.z>b.z;});
        for(const auto& r:deposits){rockShade(r);rock(r,true);}
    }

    void shadow(double x,double z,double reach,double opacity) {
        const double u=screenX(x,z),v=screenY(x,z);
        const double dx=focal*reach/aspect/z,dy=focal*reach*.41/z;
        const int lx=std::max(0,int((u-dx)*w)),hx=std::min(w,int(std::ceil((u+dx*1.43)*w)));
        const int ly=std::max(0,int((v-dy)*h)),hy=std::min(h,int(std::ceil((v+dy)*h)));
        for(int j=ly;j<hy;j++)for(int i=lx;i<hx;i++){
            const int k=j*w+i;
            if(cells[k].tag!=3)continue;
            const double d=1.-sq(((i+.5)/w-u)/dx-.23)-sq(((j+.5)/h-v)/dy);
            if(d>0)shade(k,d*d*opacity);
        }
    }

    void stillBlade(const Plants::Stroke& s,unsigned seed) {
        const double height=-s.dy;
        const int top=std::max(0,int((s.y-height)*h));
        const int bottom=std::min(h,int(std::ceil(s.y*h)));
        const auto depth=encodeDepth(s.z);
        const double visibility=mix(.32,1.,fade(-1.10,-.56,s.z));
        const bool hair=s.style==Plants::Grass;
        for(int j=top;j<bottom;j++){
            const double v=(j+.5)/h,d=(s.y-v)/height;
            if(d<0||d>1)continue;
            const double curl=fade(.57,1.,d);
            const double arc=std::sin(aquarium::pi*d);
            const double center=(s.x+s.dx*d+s.bend*arc+s.curl*curl)*w;
            const double width=s.width*w*(hair?.87+arc*.16:.35+.65*fade(.02,.36,d))
                                *(hair?1.-.91*d*d:1.-.975*fade(.48,1.,d));
            const double tip=clip((d-.57)/.43);
            const double slope=(s.dx+s.bend*aquarium::pi*std::cos(aquarium::pi*d)+s.curl*6*tip*(1-tip)/.43)*aspect/height;
            char mark=std::abs(slope)<.45?'|':std::abs(slope)>2.?'-':slope>0?'/':'\\';
            if(hair&&d>.73&&width<.78)mark='\'';
            const double flare=.61+.39*std::cos(5.2*d+tau*randomAt(seed));
            const int start=std::max(0,int(center-width-.79));
            const int end=std::min(w,int(std::ceil(center+width+.79)));
            for(int i=start;i<end;i++){
                const int k=j*w+i;
                if(depth<cells[k].depth)continue;
                const double edge=std::abs(i+.5-center);
                const double coverage=clip(.70+(width-edge)*.88);
                if(coverage<.15)continue;
                const double tint=clip(s.tone/255.+d*.28+.16*flare-.21*edge/(width+.22));
                const auto c=blend({double(s.lo[0]),double(s.lo[1]),double(s.lo[2])},
                                   {double(s.hi[0]),double(s.hi[1]),double(s.hi[2])},tint);
                coat(k,c,mark,depth,2,coverage*.96*visibility);
            }
        }
    }

    void stillLeaf(const Plants::Stroke& s) {
        const double ax=s.dx*aspect,ay=s.dy,length=std::sqrt(ax*ax+ay*ay);
        const double margin=s.width+std::abs(s.bend)+1./h;
        const int lx=std::max(0,int((s.x+std::min(0.f,s.dx)-margin/aspect)*w));
        const int hx=std::min(w,int(std::ceil((s.x+std::max(0.f,s.dx)+margin/aspect)*w)));
        const int ly=std::max(0,int((s.y+std::min(0.f,s.dy)-margin)*h));
        const int hy=std::min(h,int(std::ceil((s.y+std::max(0.f,s.dy)+margin)*h)));
        const auto depth=encodeDepth(s.z);
        const double visibility=mix(.32,1.,fade(-1.10,-.56,s.z));
        const double ex=ax/length,ey=ay/length, grid=w/aspect;
        const Colour low{double(s.lo[0]),double(s.lo[1]),double(s.lo[2])};
        const Colour high{double(s.hi[0]),double(s.hi[1]),double(s.hi[2])};
        const char line=std::abs(ex)<.43?'|':std::abs(ey)<.34?'-':ex*ey<0?'/':'\\';
        for(int j=ly;j<hy;j++)for(int i=lx;i<hx;i++){
            const int k=j*w+i;
            if(depth<cells[k].depth)continue;
            const double x=((i+.5)/w-s.x)*aspect,y=(j+.5)/h-s.y;
            const double d=(x*ex+y*ey)/length;
            if(d<=0||d>=1)continue;
            const double curve=4*d*(1-d);
            const double side=y*ex-x*ey-curve*s.bend;
            const double width=s.width*std::sqrt(curve)*(1.16-.52*d);
            const double coverage=clip(.60+(width-std::abs(side))*grid);
            if(coverage<.13)continue;
            const double rib=std::abs(side)*grid;
            const double face=side*ex<0?.09:-.069;
            const double veinPhase=5.55*d-.43*std::abs(side)/(width+.0002);
            const bool vein=veinPhase-std::floor(veinPhase)>.81&&d>.15&&d<.90;
            const double shoulder=fade(.19,.69,d)*fade(1.05,.71,std::abs(side)/(width+.001));
            const double tint=clip(s.tone/255.+.24*d+face+.21*fade(1.3,.25,rib)+.16*shoulder+.081*vein);
            const double salt=randomAt(uint32_t(k)+6113);
            const char mark=rib<.72?line:vein?(ex*ey<0?'\\':'/'):salt>.77?':':salt>.40?'.':' ';
            coat(k,blend(low,high,tint),mark,depth,2,coverage*.98*visibility);
        }
    }

    void shoot(Random& rng,double x,double z,double reach,int blades,bool broad,bool moving,double lean) {
        const double v=screenY(x,z),u=screenX(x,z);
        if(v>.999||v<.48||u<-.028||u>1.028)return;
        const double unit=focal/z;
        const double grow=reach*unit;
        const double visible=clarity(z)*mix(.66,1.,fade(11.8,4.5,z));
        const double ground=worldDepth(z-.025);
        const unsigned root=plants.rootCount;
        if(moving){
            if(root>=Plants::maxRoots||plants.strokeCount+blades>1200)return;
            plants.roots[plants.rootCount++]={float(u),float(v+.001),float(grow*1.14),float(rng.range(.058,.184))};
        }
        const Colour local=blend(water(u,v),{77,136,153},fade(6.8,10.5,z)*.29);
        const bool fresh=rng()>.40;
        const auto lo=blend(local,fresh?Colour{72,133,53}:Colour{69,132,77},visible*.93);
        const auto hi=blend(local,fresh?Colour{190,220,101}:Colour{156,200,106},visible*.92);
        const auto pigment=[&](Plants::Stroke& stroke){
            const auto a=lo*rng.range(.90,1.07),b=hi*rng.range(.94,1.08);
            stroke.lo[0]=byte(a.r);stroke.lo[1]=byte(a.g);stroke.lo[2]=byte(a.b);
            stroke.hi[0]=byte(b.r);stroke.hi[1]=byte(b.g);stroke.hi[2]=byte(b.b);
        };
        if(!moving&&broad&&rng()<.37){
            // A creeping shoot carries alternate, translucent lanceolate
            // leaves. Its tip lies downstream of the rooted end.
            const double direction=rng()>.21?1.:-1.;
            Plants::Stroke runner{};
            runner.x=float(u);runner.y=float(v);runner.z=float(ground+.018);
            runner.dx=float(direction*grow*rng.range(.89,1.75)/aspect);
            runner.dy=float(-grow*rng.range(.43,.78));
            runner.width=float(grow*.035);
            runner.style=Plants::Ribbon;runner.tone=104;
            pigment(runner);
            stillBlade(runner,rng.state);
            for(int n=0;n<5;n++){
                const double a=(n+1)*.153;
                const double spread=rng.range(.41,.92)*(1.-.26*a),side=n%2==0?1.:-1.;
                Plants::Stroke leaf{};
                leaf.x=float(u+runner.dx*a);leaf.y=float(v+runner.dy*a);
                leaf.dx=float(grow*(.39+side*.36+n*.025)*direction/aspect);
                leaf.dy=float(-grow*spread*(side>0?.57:.15));
                leaf.width=float(grow*(.071+.055*spread));
                leaf.bend=float(grow*side*.062);
                leaf.z=runner.z+float(.005+n*.0025);leaf.tone=byte(rng.range(119,164));
                pigment(leaf);
                stillLeaf(leaf);
            }
            return;
        }
        for(int n=0;n<blades;n++){
            const double len=rng.range(.40,1.)*grow;
            const double arch=rng.bell();
            const double base=u+rng.bell()*unit*.075;
            const double turn=arch*len/aspect;
            const auto kind=broad?(n%4==0?Plants::Ribbon:Plants::Oval):rng()>.25?Plants::Grass:Plants::Ribbon;
            Plants::Stroke stroke{};
            stroke.x=float(base);stroke.y=float(v+.001+unit*rng.range(-.025,.024));
            stroke.dx=float(turn*(broad?1.57:.81)+len*lean/aspect);
            stroke.dy=float(-len*(kind==Plants::Oval?.84:1.));
            stroke.width=float(rng.range(.011,.024)*unit*(kind==Plants::Oval?1.48:kind==Plants::Ribbon?1.12:.34));
            stroke.bend=float(kind==Plants::Oval?arch*len*.23:(.29*arch-.17*lean)*len/aspect);
            stroke.curl=float(kind==Plants::Oval?0.:rng.bell()*len*.58/aspect);
            stroke.z=float(clip(ground+(n+2)*.0022,-1.12,.65));
            stroke.root=uint16_t(root);stroke.style=kind;stroke.tone=byte(rng.range(76,173));
            pigment(stroke);
            if(moving)plants.strokes[plants.strokeCount++]=stroke;
            else if(kind==Plants::Oval)stillLeaf(stroke);
            else stillBlade(stroke,rng.state);
        }
    }

    struct Patch {double x,z,wide,deep,tall;int shoots;bool broad;double lean;};

    void foliage() {
        constexpr Patch beds[] = {
            {-5.75,11.0,1.45,.86,.48,21,false,.20}, {5.40,10.75,1.34,.93,.51,22,false,.18},
            {-5.3,10.0,.83,.83,.24,17,false,.15}, {-3.52,9.02,1.24,.74,.36,21,false,.22},
            {-1.21,8.31,.87,.46,.23,16,true,.25}, {1.61,9.15,.98,.52,.33,18,false,.06},
            {4.18,8.71,1.27,.89,.43,19,false,.05}, {3.44,7.40,.85,.56,.29,15,true,.20},
            {-3.39,7.00,.91,.73,.44,21,false,.12}, {-4.36,6.26,.84,.52,.41,19,false,.22},
            {-.02,6.96,.78,.51,.27,13,false,.21}, {2.50,6.39,.71,.49,.33,20,false,.26},
            {-2.99,5.35,.63,.55,.38,16,true,.18}, {-2.48,5.01,.56,.57,.32,17,false,.23},
            {3.07,5.25,.62,.56,.46,21,false,.17}, {3.83,5.02,.98,.78,.53,20,false,.18},
            {1.79,4.77,.68,.64,.24,17,true,.17}, {2.16,4.45,.80,.54,.39,18,false,.25},
            {-1.76,4.08,.78,.66,.50,23,false,.24}, {-2.41,3.82,.59,.59,.35,16,true,.13},
            {-1.72,4.36,.35,.34,.80,10,false,.33}, {-2.17,4.28,.33,.37,.67,8,false,.39},
            {3.10,5.53,.37,.38,.75,9,false,.48}, {2.43,4.99,.41,.40,.62,8,false,.39},
            {-1.02,3.70,.49,.42,.32,17,false,.21}, {2.21,3.85,.57,.54,.35,24,true,.20},
            {-.61,3.47,.60,.31,.19,16,true,.28}, {1.74,3.33,.35,.38,.29,11,false,.22},
            {2.92,3.65,.81,.54,.41,19,false,.33}, {-1.93,2.91,.56,.49,.32,17,false,.22},
            {2.49,2.97,.46,.53,.26,18,true,.22}, {1.52,2.99,.48,.36,.18,14,false,.28},
            {-.89,2.80,.59,.51,.16,16,true,.30}, {-1.65,2.26,.42,.41,.27,14,false,.25},
            {1.67,2.38,.44,.36,.28,16,false,.24}, {1.05,2.07,.42,.26,.20,19,true,.25},
            {.63,2.31,.30,.24,.15,12,true,.30},
            {-1.32,1.93,.48,.23,.17,13,true,.28}, {1.47,1.89,.40,.34,.21,15,false,.30}
        };
        struct Shoot {double x,z,reach,lean;int blades;bool broad,moving;};
        std::vector<Shoot> roots;
        Random rng{34333};
        for(const auto& bed:beds){
            shadow(bed.x,bed.z,bed.wide,.31*clarity(bed.z)*fade(14.5,6.,bed.z));
            for(int n=0;n<bed.shoots;n++){
                const double dx=rng.bell(), dz=rng.bell();
                const double spread=.63+.37*fade(.16,.84,std::abs(dx));
                const double x=bed.x+dx*bed.wide,z=bed.z+dz*bed.deep+.18*dx;
                const double height=bed.tall*spread*rng.range(.53,1.30);
                const bool broad=bed.broad&&rng()>.22;
                const bool moving=bed.z<6.5&&rng()<.29;
                roots.push_back({x,z,height,bed.lean+rng.range(-.12,.12),
                                 int(rng.range(broad?4:5,broad?8:11)),broad,moving});
            }
        }
        // Small runners break the edges of the sand without filling the run.
        for(int i=0;i<88;i++){
            const double z=rng.range(1.91,6.52);
            const double x=channelX(z)+(rng()>.52?1.:-1.)*rng.range(.82,1.37)+rng.bell()*.31;
            roots.push_back({x,z,rng.range(.062,.144),.24,int(rng.range(3,7)),rng()>.26,false});
        }
        std::sort(roots.begin(),roots.end(),[](const auto& a,const auto& b){return a.z>b.z;});
        for(const auto& root:roots)shoot(rng,root.x,root.z,root.reach,root.blades,
                                         root.broad,root.moving,root.lean);
    }
};
}

inline void shoal(int width,int height,aquarium::Site* cells,aquarium::Plants& plants) {
    plants.version=aquarium::Plants::format;
    plants.backdrop=12;
    plants.rootCount=0;
    plants.strokeCount=0;
    detail::Bank bank{width,height,cells,plants,std::vector<float>(width*height)};
    bank.base();
    for(const auto& r:detail::shelves)bank.rockShade(r);
    bank.gravel();
    for(const auto& r:detail::shelves)bank.rock(r,false);
    bank.foliage();
}
}
