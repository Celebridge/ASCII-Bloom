#pragma once
#include "Aquatic.hpp"
#include <array>

namespace aquarium {
// Orthographic side elevation, y positive down. z runs from the rear
// glass (0) toward the viewer (1). The underside of the surface recedes
// into the picture. Its rear edge is not an optical interface.
struct RiverLight {
    static constexpr int cols=240,rows=112,depth=48,nx=2*cols,nz=depth;
    static constexpr int bandCount=8;
    static constexpr double back=.138, foreshorten=.159, tankDepth=.74;
    struct Dir { double x,y,z; };
    struct Surface { float height,sx,sz,incident,glint; };
    struct Field {
        float values[rows][cols]{};
        void add(float x,float y,float energy){
            const int i=int(x),j=int(y);
            if(!(x>=0 && i<cols-1 && y>=0 && j<rows-1))return;
            x-=i;y-=j;
            const float low=energy*(1-y),high=energy*y;
            values[j][i]+=low*(1-x);values[j][i+1]+=low*x;
            values[j+1][i]+=high*(1-x);values[j+1][i+1]+=high*x;
        }
        double at(double x,double y)const{
            const float u=clip(x)*(cols-1),v=clip(y)*(rows-1);
            int i=std::min(int(u),cols-2),j=std::min(int(v),rows-2);
            const auto* a=values[j];const auto* b=values[j+1];
            return mix(mix(a[i],a[i+1],u-i),mix(b[i],b[i+1],u-i),v-j);
        }
        // Resample the vertical axis once per scanline. Each cell can
        // reuse the result, even with per-cell surface roughness.
        struct Scanline {
            float sample[cols];
            float at(float u) const {
                const int i=std::min(int(u),cols-2);
                return sample[i]+(sample[i+1]-sample[i])*(u-i);
            }
        };
        void row(Scanline& out,double y) const {
            const float v=clip(y)*(rows-1);
            const int j=std::min(int(v),rows-2);
            const float a=v-j;
            for(int i=0;i<cols;i++)
                out.sample[i]=values[j][i]+(values[j+1][i]-values[j][i])*a;
        }
        void soften(){
            for(auto&line:values){
                float prev=line[0];
                for(int i=0;i<cols-1;i++){
                    float curr=line[i];
                    line[i]=.25f*(prev+2*curr+line[i+1]);prev=curr;
                }
            }
            for(int i=0;i<cols;i++){
                float prev=values[0][i];
                for(int j=0;j<rows-1;j++){
                    float curr=values[j][i];
                    values[j][i]=.25f*(prev+2*curr+values[j+1][i]);prev=curr;
                }
            }
        }
    };
    Field shafts,glass,floor;
    struct Wavelet { float basis[2*bandCount]; float aperture; };
    std::array<Wavelet,(nx+1)*(nz+1)> waves;
    std::array<Surface,(nx+1)*(nz+1)> tile{};
    static constexpr int index(int i,int k){return k*(nx+1)+i;}
    static constexpr double rates[bandCount]={2.11,2.72,3.73,4.79,1.65,5.57,3.26,-3.75};
    static double bell(double v){return exp(-v*v);}
    static Dir bend(Dir incident,double hx,double hz){
        // Normal into the air. Use the air/water index ratio, not a
        // constant screen-space shear. The incoming vector has unit length.
        const double inv=1./sqrt(1.+hx*hx+hz*hz);
        const double c=(incident.y-hx*incident.x-hz*incident.z)*inv;
        constexpr double eta=1./1.333;
        const double k=(eta*c-sqrt(1.-eta*eta*(1.-c*c)))*inv;
        return {eta*incident.x+k*hx,eta*incident.y-k,eta*incident.z+k*hz};
    }
    explicit RiverLight(double lightOffset=0.,double spread=1.){
        for(int k=0;k<=nz;k++)for(int i=0;i<=nx;i++){
            double x=double(i)/nx,z=double(k)/nz;
            auto& w=waves[index(i,k)];
            double X=(1.034-x)*ar,Z=(z-.46)*tankDepth;
            const double r=sqrt(X*X+Z*Z);
            const double jet=exp(-.98*r)*(.48+.52*bell((Z-.08*X)/(.11+.23*X)));
            const double flow=.50+.67*jet+.29*x;
            auto basis=[&](int b,double amp,double phi){
                w.basis[2*b]=amp*sin(phi);w.basis[2*b+1]=amp*cos(phi);
            };
            // Ripples fan out from a return just outside the right edge.
            // Long waves persist, capillary detail dies out near the centre.
            basis(0,.00252*flow,-24.6*r+.36*sin(7.3*Z));
            basis(1,.00172*flow,-39.5*X-11.2*Z+.62*sin(10.4*Z+1.7*X));
            basis(2,.00102*(.22+1.34*jet),-64.3*r+2.11*Z);
            basis(3,.00059*(.10+1.42*jet),-98.*X+26.*Z+.47*sin(28.*Z));
            basis(4,.00106,13.15*X+14.63*Z+.25*sin(11.5*X));
            basis(5,.00039*(.06+1.54*jet),-129.1*r+14.01*Z+.21*sin(13.*X));
            basis(6,.00114*(.52+.21*x+.70*jet),-14.83*X-68.2*Z+.76*sin(12.2*X+.27));
            basis(7,.00072*(.39+.44*x+.65*jet),21.7*X-92.4*Z+1.18*sin(8.4*X-1.1));
            // Broad openings in a single static light above the tank.
            const double u=.5+(x-.5-lightOffset-.037*(z-.5))/spread;
            double mask=.42*bell((u-.267)/.066)+.96*bell((u-.464)/.092)
                       +.85*bell((u-.569)/.067)+.66*bell((u-.731)/.095);
            double breaks=.49+.34*sin(48*u+.59)+.22*sin(107*u+2.33)+.13*cos(203*u+.71);
            breaks=clip(breaks,.078,1.23);
            w.aperture=mask*breaks*(.39+.67*bell((z-.51)/.37));
        }
    }
    static double scale(double c){return c/(.78+.31*c);}
    void trace(double time,double ax=-.715,double az=-.412,double glancing=0.){
        shafts={};glass={};floor={};
        float clock[2*bandCount];
        for(int b=0;b<bandCount;b++){
            clock[2*b]=cos(time*rates[b]);clock[2*b+1]=sin(time*rates[b]);
        }
        for(int p=0;p<int(tile.size());p++){
            float h=0;
            for(int b=0;b<2*bandCount;b++)h+=clock[b]*waves[p].basis[b];
            tile[p].height=h;
        }
        const double inv=1./sqrt(1.+ax*ax+az*az);
        const Dir incoming{ax*inv,inv,az*inv};
        for(int k=0;k<=nz;k++){
            const int near=std::min(k+1,nz),far=std::max(k-1,0);
            const double z=double(k)/nz;
            for(int i=0;i<=nx;i++){
                const int a=std::max(0,i-1),b=std::min(nx,i+1);
                const int p=index(i,k);
                auto& wave=tile[p];
                double dx=(tile[index(b,k)].height-tile[index(a,k)].height)*nx/((b-a)*ar);
                double dz=(tile[index(i,near)].height-tile[index(i,far)].height)*nz/((near-far)*tankDepth);
                const Dir ray=bend(incoming,dx,dz);
                const double x=double(i)/nx;
                const double slopeX=ray.x/(ray.y*ar),slopeZ=ray.z/(ray.y*tankDepth);
                wave.sx=dx;wave.sz=dz;
                double energy=waves[p].aperture*clip(1.+.62*dx+.36*dz,.72,1.2);
                if(glancing>0){
                    // The sun seen through a wrinkle occupies a narrow set of
                    // directions. Emphasize the rays that momentarily line up
                    // with the observer before projecting into the water.
                    double lobe=(dx*.89+dz*.57-.009)/.031;
                    energy*=1.+glancing*(1.77/(1.+lobe*lobe)-.98);
                }
                wave.incident=energy;
                const double caustic=bell((dz-.026+.18*dx)/.026);
                wave.glint=(.05+.95*caustic)*(.21+energy);
                const double start=back+wave.height-foreshorten*z;
                const double advance=1.-foreshorten*slopeZ;
                const double drop=.69-wave.height;
                const double wallHit=slopeZ<0?-z/slopeZ:2.;
                const double end=min(drop,wallHit);
                if(wallHit<drop){
                    glass.add(float((x+end*slopeX)*cols-.5),float((start+end*advance)*rows-.5),float(energy*1.8));
                }else{
                    double dest=z+end*slopeZ;
                    floor.add(float((x+end*slopeX)*cols-.5),float(dest*rows-.5),float(energy*1.12));
                }
                // Integrate scattered light on a handful of stratified
                // depth slices. A photon stops at the wall or substrate.
                if(k%6!=3)continue;
                int first=std::max(0,int(ceil(start*rows-.5)));
                int last=std::min(rows,int(ceil((start+end*advance)*rows-.5)));
                double v=((first+.5)/rows-start)/advance;
                float pos=float((x+v*slopeX)*cols-.5);
                const float step=float(slopeX*cols/(rows*advance));
                const float power=float(energy*(6./nz)*(double(cols)/nx));
                for(int j=first;j<last;j++,pos+=step){
                    if(pos<0 || pos>=cols-1)continue;
                    const int q=int(pos);
                    float f=pos-q;
                    shafts.values[j][q]+=power*(1-f);
                    shafts.values[j][q+1]+=power*f;
                }
            }
        }
        shafts.soften();glass.soften();floor.soften();
    }
    // The same height field supplies the silhouette and the glints on
    // the underside. Project back into that sheet before choosing a mark.
    struct View { double light,reflection,crest; };
    struct Column {int i;double w,rim,glow;};
    Column column(double x)const{
        const double col=x*nx;
        const int i=std::min(nx-1,int(col));
        const double w=col-i;
        return {i,w,back+mix(tile[i].height,tile[i+1].height,w),
                .108+.173*x+.225*bell((x-.86)/.123)};
    }
    View visible(const Column& col,double y,double v,double seed)const{
        const int i=col.i;
        const double w=col.w,rim=col.rim,glow=col.glow;
        // At five widths from the edge its contribution is below 1e-10.
        if(y>rim+.035)return {};
        double roof=fade(rim+.022,rim-.038,y);
        double depth=clip((rim-y)/foreshorten);
        double est=tile[index(i,int(depth*nz))].height;
        double k=clip((back+est-y)/foreshorten)*nz;
        int j=std::min(nz-1,int(k));
        auto value=[&](float Surface::*member){
            int p=index(i,j);
            return mix(mix(tile[p].*member,tile[p+1].*member,w),
                       mix(tile[p+nx+1].*member,tile[p+nx+2].*member,w),k-j);
        };
        const double dz=value(&Surface::sz),dx=value(&Surface::sx);
        const double line=bell((dz+.17*dx-.005-.006*v)/.019);
        const double incoming=value(&Surface::incident);
        const double sheen=clip(glow+.89*sqrt(incoming));
        const double turn=clip(11.6*dz-1.18*dx+.10);
        const double glint=(.56*line+.35*value(&Surface::glint)+.09*turn)*sheen;
        const double face=fade(.154,.004,y);
        const double foam=.014+.061*incoming+(.54+.34*seed)*glint*glint+.074*turn*sheen;
        const double edge=y<rim-.035?0.:bell((rim-y)/.007)*(.048+.62*glint);
        const double charWeight=clip(roof*(.32+.27*face+.75*glint));
        return {foam*roof*(.39+.83*face)+.091*edge,charWeight,glint};
    }
}; // RiverLight
}
