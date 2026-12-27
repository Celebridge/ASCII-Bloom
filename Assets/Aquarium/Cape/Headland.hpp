#pragma once
#include "Aquarium/Tank.hpp"
#include <array>
#include <vector>

// This mesh and the lighting pass only run at build time. The wallpaper
// receives the same six-byte character records as the other aquariums.
namespace cape {
using aquarium::Site;
using aquarium::ar;
using aquarium::clip;
using aquarium::mix;
using aquarium::fade;
using aquarium::sq;
using aquarium::grainAt;
using aquarium::pick;
using aquarium::code;
using std::abs;
using std::min;
using std::max;

struct Point {
    double x,y,z;
    Point operator+(Point q)const{return {x+q.x,y+q.y,z+q.z};}
    Point operator-(Point q)const{return {x-q.x,y-q.y,z-q.z};}
    Point operator*(double s)const{return {x*s,y*s,z*s};}
    double dot(Point q)const{return x*q.x+y*q.y+z*q.z;}
    Point unit()const{return *this*(1./sqrt(max(1e-14,dot(*this))));}
};
using Colour=Point;
inline Point at(double u,double v,double z){return {u*ar,v,z};}
inline Colour rgb(int n){return Colour{double(n>>16),double((n>>8)&255),double(n&255)};}
inline Colour between(Colour a,Colour b,double k){return a+(b-a)*clip(k);}
inline uint8_t channel(double v){return uint8_t(clip(v+.5,0.,255.));}
inline double grain(int x,int y,int seed){
    return grainAt(uint32_t(x)*372877u+uint32_t(y)*43853u+uint32_t(seed)*20051u);
}
inline double noise(double x,double y,int seed){
    int a=int(floor(x)),b=int(floor(y));
    x=fade(0,1,x-a);y=fade(0,1,y-b);
    return mix(mix(grain(a,b,seed),grain(a+1,b,seed),x),
               mix(grain(a,b+1,seed),grain(a+1,b+1,seed),x),y)-.5;
}
inline double softMin(double a,double b,double r){
    const double t=max(r-abs(a-b),0.)/r;
    return min(a,b)-r*t*t*.25;
}
inline double blob(Point p,Point radii){
    return (sqrt(sq(p.x/radii.x)+sq(p.y/radii.y)+sq(p.z/radii.z))-1)*min({radii.x,radii.y,radii.z});
}
constexpr Point sun{.429,-.857,.286};

struct Headland {
    int w,h;
    Site* field;
    std::vector<float> front;
    Headland(int width,int height,Site* base):w(width),h(height),field(base),front(w*h){
        for(int i=0;i<w*h;i++)front[i]=base[i].depth*.01f;
    }
    void put(int i,int j,double z,int glyph,Colour c,int tag,double opacity=1){
        int k=j*w+i;
        if(front[k]>z||opacity<.1)return;
        auto& a=field[k];
        if(opacity<1.)c=between({double(a.r),double(a.g),double(a.b)},c,opacity);
        front[k]=float(z);
        a={channel(c.x),channel(c.y),channel(c.z),uint8_t(glyph),
           int8_t(std::round(clip(100*z,-127,127))),uint8_t(tag)};
    }
    template<typename F> void area(double x0,double y0,double x1,double y1,F visit){
        int l=max(0,int(floor(x0*w/ar))),r=min(w,int(ceil(x1*w/ar)));
        int t=max(0,int(floor(y0*h))),b=min(h,int(ceil(y1*h)));
        for(int j=t;j<b;j++)for(int i=l;i<r;i++)visit(i,j,ar*(i+.5)/w,(j+.5)/h);
    }
    // Overlapping stone lobes with two undercuts and an oblique tunnel.
    // In the camera coordinates +y runs down, +z points out of the screen.
    static double cliff(Point p){
        const double u=p.x/ar;
        double field;
        if(u<.48){
            field=blob(p-at(.012,1.058,-.03),{.41,.254,.233});
            field=softMin(field,blob(p-at(.122,.958,-.096),{.22,.126,.21}),.054);
            field=softMin(field,blob(p-at(.19,1.074,.109),{.282,.157,.252}),.061);
            field=softMin(field,blob(p-at(-.035,1.066,.237),{.27,.167,.19}),.036);
            field=softMin(field,blob(p-at(.306,1.055,-.156),{.197,.087,.16}),.043);
        }else{
            field=blob(p-at(1.039,.835,-.007),{.225,.330,.267});
            field=softMin(field,blob(p-at(.791,.858,-.032),{.137,.21,.218}),.074);
            field=softMin(field,blob(p-at(.849,.693,-.051),{.313,.106,.197}),.048);
            field=softMin(field,blob(p-at(.932,.637,-.122),{.264,.09,.155}),.056);
            field=softMin(field,blob(p-at(.746,.721,-.151),{.158,.055,.118}),.049);
            // The bore narrows with distance and bends to the left.
            Point q=p-at(.862,.837,.0);
            q.x-=.113*p.z+.018*sin(13*p.y);
            q.y-=.296*p.z-.024*sin(p.x*13.9);
            const double tunnel=(sqrt(sq(q.x/(.137+.11*p.z))+sq(q.y/.149))-1)*.137;
            field=-softMin(-field,tunnel,.021);
            field=softMin(field,blob(p-at(.744,1.02,.14),{.264,.156,.183}),.042);
            field=softMin(field,blob(p-at(.98,1.015,.091),{.35,.097,.265}),.036);
            field=softMin(field,blob(p-at(.634,1.032,.012),{.188,.087,.169}),.038);
            field=softMin(field,blob(p-at(.689,.921,.157),{.134,.072,.12}),.024);
            field=softMin(field,blob(p-at(.964,.976,.305),{.175,.092,.077}),.023);
        }
        if(field>.062)return field;
        const double stratum=p.y+.158*p.x-.097*p.z;
        const double seam=noise(10*p.x-7*p.z,58*stratum,79);
        return field+.041*noise(p.x*12+.9*p.z,17*p.y+5*p.z,174)+.021*seam
            +.012*noise(p.x*52+19*p.z,92*stratum,375)
            +.0036*noise(p.x*146-33*p.z,174*stratum,813);
    }
    static Point normal(Point p){
        constexpr Point dx{.0032,0,0},dy{0,.0032,0},dz{0,0,.0032};
        return Point{cliff(p+dx)-cliff(p-dx),cliff(p+dy)-cliff(p-dy),cliff(p+dz)-cliff(p-dz)}.unit();
    }
    static Colour stone(Point p,Point n,double grit,double seam,double shade){
        const double beam=max(0.,n.dot(sun));
        const double lip=fade(.24,.9,-n.y);
        const double mist=fade(.2,-.34,p.z);
        const double mineral=noise(16*p.x+11*p.z,27*p.y,119);
        auto base=between(rgb(0x25455c),rgb(0x526260),mineral+.30+.30*lip);
        double value=(.305+.55*beam+.19*lip+.14*seam+.16*grit)*shade;
        Colour result=base*value+rgb(0x2c5768)*(.31*beam*shade)+rgb(0x4c3c2c)*(.048*grit);
        return between(result,rgb(0x0d374b),.45*mist);
    }
    void headland(){
        area(0,.443,ar,1,[&](int i,int j,double x,double y){
            if((x<.48*ar&&y<.735)||(x>.365*ar&&x<.505*ar))return;
            Point p{x,y,.48};
            double d=1.,prior=p.z;
            for(int n=0;n<120&&p.z>-.53;n++){
                d=cliff(p);
                if(d<=.0007)break;
                prior=p.z;
                p.z-=clip(.81*d,.0027,.11);
            }
            if(d>.0007)return;
            for(int it=0;it<4;it++){
                double m=(prior+p.z)*.5;
                if(cliff({x,y,m})>.0007)prior=m;
                else p.z=m;
            }
            auto n=normal(p);double shade=1.;
            for(double distance:{.011,.028,.061,.125}){
                double hit=cliff(p+sun*distance);
                shade*=.75+.25*fade(-.008,.38*distance,hit);
            }
            const double grit=grain(i,j,418)-.5;
            const double grainLine=y+.158*x-.097*p.z;
            const double seam=noise(64*x,grainLine*155,103);
            const double catchLight=clip(-n.y+.096*grit);
            const auto mark=seam<-.26?pick(" .,';:",grit+.5):
                catchLight>.4?pick("~-+=vrrsx#%",.25+.53*catchLight+.36*grit):
                pick(" .,:;!i/rtx+o",.21+.53*max(.0,n.dot(sun))+.36*grit+.21*seam);
            put(i,j,p.z,mark,stone(p,n,grit,seam,shade),1);
        });
    }
    #include "Colony.inc"
    void develop(){
        headland();
        garden();
        shadeContacts();
    }
};
}
