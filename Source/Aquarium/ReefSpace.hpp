#pragma once
#include "Aquatic.hpp"

namespace aquarium {
// Both ocean species are drawn from the same school camera. Bake and
// play through the same lenses so the obstacle margins do not drift.
struct ShoalView {double width,height,centre;};
constexpr ShoalView scadView{.9765,.8085,.420};
constexpr ShoalView fusilierView{.9565,.8145,.439};
constexpr ShoalView reefView{(scadView.width+fusilierView.width)*.5,
                            (scadView.height+fusilierView.height)*.5,
                            (scadView.centre+fusilierView.centre)*.5};
constexpr double shoalEye=1.52;

// A second representation of the same hardscape for motion. The view
// grid resolves fine branches; this field has real depth on both sides
// of a branch, and is shared by all six character densities.
struct ReefSpace {
    static constexpr int nx=128,ny=72,nz=96,n=nx*ny*nz;
    static constexpr double scale=72.,back=-.75;
    static constexpr int index(int ix,int iy,int iz){return (iz*ny+iy)*nx+ix;}
    int8_t distance[n];
    // The outer reef's flexible fans sweep across adjacent character
    // cells. Reserve their travel without changing the visible surfaces.
    double sway=0;
    static constexpr double frondReach(int h){return h==8?1./scale:0.;}
    // A small, fixed offset for each fish at the centre of the 12-second
    // handoff. Zero if the straight interpolation has clear water.
    struct Bend {float x,y,z;};
    static constexpr int schoolSize=72;
    Bend bridge[schoolSize]{};
    struct Sample { double gap,du,dv,dz; };
    // Signed distance in view heights and its gradient. The same eight
    // samples give an interpolated normal without six extra field reads.
    Sample read(double u,double v,double z)const{
        double x=clip(u*nx-.5,0.,nx-1.);
        double y=clip(v*ny-.5,0.,ny-1.);
        double w=clip((z-back)*scale-.5,0.,nz-1.);
        int ix=std::min(int(x),nx-2),iy=std::min(int(y),ny-2),iz=std::min(int(w),nz-2);
        const auto *a=distance+index(ix,iy,iz),*b=a+nx*ny;
        x-=ix;y-=iy;w-=iz;
        const double a0=mix(a[0],a[1],x),a1=mix(a[nx],a[nx+1],x);
        const double b0=mix(b[0],b[1],x),b1=mix(b[nx],b[nx+1],x);
        const double f=mix(a0,a1,y),g=mix(b0,b1,y);
        const double df=mix(a[1]-a[0],a[nx+1]-a[nx],y);
        const double dg=mix(b[1]-b[0],b[nx+1]-b[nx],y);
        return {mix(f,g,w)/ (4*scale),.25*mix(df,dg,w),.25*mix(a1-a0,b1-b0,w),.25*(g-f)};
    }
    // Sample the pressure ahead of the nose, in the school camera. Its
    // lens differs from the exhibit lens. These coefficients are the
    // midpoint of the scad and fusilier transforms in Passage::append.
    template<bool group=true,typename Body> inline double steer(const Body& f,double& x,double& y,double& z)const{
        constexpr double lens=group?shoalEye:exhibitEye;
        constexpr double sx=group?reefView.width:1.,sy=group?reefView.height:1.,k=exhibitEye/lens;
        constexpr double level=group?reefView.centre:centre;
        const double mag=lens/(lens-f.z);
        const auto probe=[&](double reach){
            const double px=f.x+reach*f.ux,py=f.y+reach*f.uy,pz=f.z+reach*f.uz;
            const double m=lens/(lens-pz);
            const Sample s=read(.5+px*m*sx/ar,level-py*m*sy,pz*k);
            const double gx=s.du*sx*m,gy=-s.dv*sy*m;
            const double gz=s.dz*k+(gx*px+gy*py)/(lens-pz);
            const double inv=1./sqrt(.002+gx*gx+gy*gy+gz*gz);
            return Sample{s.gap,gx*inv,gy*inv,gz*inv};
        };
        const double size=.50*f.L*mag;
        auto body=probe(0.);
        if(body.gap>.206+size+.43*f.v*mag)return 1.;
        auto nose=probe(.37*f.L);
        auto look=probe(.37*f.L+.37*f.v);
        const double margin=.047+.42*size+sway;
        const double q=fade(margin+.110,margin-.005,body.gap);
        const double t=fade(margin+.088,margin-.017,nose.gap);
        const double r=fade(margin+.061,margin-.018,look.gap);
        if(q+t+r<.00001)return 1.;
        // The nearer normal wins if the projected nose has already
        // crossed a slender twig and sees the normal of its other face.
        const double front=t*(1.-.6*q),far=r*(1.-.86*max(q,t));
        double gx=q*body.du+front*nose.du+far*look.du;
        double gy=q*body.dv+front*nose.dv+far*look.dv;
        double gz=q*body.dz+front*nose.dz+far*look.dz;
        const double inv=1./sqrt(1e-10+gx*gx+gy*gy+gz*gz);
        gx*=inv;gy*=inv;gz*=inv;
        const double closing=-(gx*f.ux+gy*f.uy+gz*f.uz);
        const double pressure=max(q,max(t*.9,r*.63));
        const double urgency=fade(.22,1.,pressure);
        const double impact=fade(-.42,.75,closing)*pressure;
        const double push=pressure*max(0.,-(x*gx+y*gy+z*gz))+2.4*urgency+2.45*impact;
        x+=push*gx;y+=push*gy;z+=push*gz;
        // Pick a tangent in the open water before making the bank.
        const double head=fade(.39,.94,closing)*pressure;
        const double side=f.lane>=0?1.:-1.;
        x+=head*(-1.24*f.uz*side-.46*signum(f.x));
        y+=head*1.06;
        z+=head*1.27*f.ux*side;
        return 1.-.85*urgency*fade(-.28,.58,closing);
    }
};
static_assert(sizeof(ReefSpace)==ReefSpace::n+sizeof(double)+ReefSpace::schoolSize*sizeof(ReefSpace::Bend));

constexpr bool reefRun(int h){return h==8 || h==20 || h==21;}
}
