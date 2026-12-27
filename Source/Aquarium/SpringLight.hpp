#pragma once
#include "Tank.hpp"
#include <vector>
#include <algorithm>
#include <cmath>

namespace aquarium {

// A shallow body of water lit from above and to the left. All three visible
// effects (surface, suspended light and sand) trace the very same wave sheet.
// The paths and colours are sampled on the character grid, never at 5K.
class SpringLight {
    using Field=RiverLight::Field;
    struct Channel {float key,rim,fill;};
    bool grove;
    int lamp;
    float centre,ax,sky,tilt=0;
    std::vector<Channel> window;
    Field bottom{};
    static float bell(float q){
        float d=1.f+.25f*q*q;
        return 1.f/(d*d*d*d);
    }
    static float unit(float a){return std::max(0.f,std::min(a,1.f));}
    static float edge(float a,float b,float x){
        float q=unit((x-a)/(b-a));return q*q*(3-2*q);
    }
    static float peak(float a){return a/(.64f+.54f*a);}
    // Three different widths of opening in the riparian canopy. The edge
    // of each sunbeam is modulated by the refracting surface underneath it.
    float aperture(float u,float z)const{
        float s=u+.022f*(z-.4f);
        float cloud=bell((s-centre)/(lamp==1?.084f:.184f));
        float a=.45f*bell((s-centre+.265f)/.093f)+.65f*bell((s-centre-.27f)/.098f);
        float opening=.56f+.26f*std::sin(59.7f*s+.75f*z)+.15f*std::sin(99*s-1.3f*z+.83f)
                             +.13f*std::cos(184*s+1.6f*z)+.06f*std::sin(268*s-2.7f*z);
        float ripple=.84f+.12f*std::cos((z-.43f)*6+.81f*s);
        return (.075f+std::max(.046f,opening)*(cloud+.68f*a+.16f))*ripple;
    }
    void placeLights(int width){
        const int n=width*2;
        window.resize(n+1);
        for(int i=0;i<=n;i++){
            float x=(i-width*.5f)/width;
            float main=bell((x-centre)/(lamp==1?.073f:.141f));
            float near=.49f*bell((x-centre+.256f)/.10f)+.75f*bell((x-centre-.29f)/.137f);
            float opening=aperture(x,.52f);
            window[i]={main+.62f*near,opening,near};
        }
    }
    // Reproject a denser set of ray bundles onto the bed. Only the crease
    // intersections become pale. The stone and sand texture stays attached
    // to the bottom instead of sliding with the incident light.
    void caustics(){
        bottom={};
        constexpr int nx=RiverLight::nx,nz=RiverLight::nz;
        constexpr float stepX=float(RiverLight::cols)/(nx*1.f);
        constexpr float stepZ=float(RiverLight::rows)/(nz*4.f);
        const double v=1./std::sqrt(1.+ax*ax+.053*.053);
        const RiverLight::Dir sun{ax*v,v,-.053*v};
        const auto centreRay=RiverLight::bend(sun,0.,0.);
        const float dx0=centreRay.x/centreRay.y, dz0=centreRay.z/centreRay.y;
        // Coordinates on the receiver are measured relative to the flat
        // solution. That also admits sky just outside the camera frustum.
        struct Foot {float x,z,energy;};
        std::array<Foot,nx+1> last{},next{};
        for(int k=0;k<=nz;k++){
            float z=float(k)/nz;
            for(int i=0;i<=nx;i++){
                int source=i-int(.126f*nx);
                source=source<0?-source:source;
                const auto& p=skyLight.tile[RiverLight::index(source,k)];
                const auto b=RiverLight::bend(sun,p.sx,p.sz);
                float advance=.70f-p.height;
                float x=stepX*i+(b.x/b.y-dx0)*advance*(RiverLight::cols/ar);
                float depth=z*RiverLight::rows+(b.z/b.y-dz0)*advance*(RiverLight::rows/RiverLight::tankDepth);
                float light=.60f+.36f*p.incident;
                next[i]={x,depth,light};
            }
            if(k)for(int i=0;i<=nx;i++){
                Foot a=last[i],b=next[i];
                for(int s=0;s<4;s++){
                    float d=(s+.5f)*.25f;
                    float u=a.x+(b.x-a.x)*d,y=a.z+(b.z-a.z)*d;
                    bottom.add(u,y,(a.energy+d*(b.energy-a.energy))*stepX*stepZ);
                }
            }
            last=next;
        }
        bottom.soften();
    }
    // A small highlight burns into a letter before illuminating its background.
    static uint8_t stroke(uint8_t ch,float energy,float grain){
        if(energy>.80f&&grain>.35f)return code(grain>.76f?'=':'~');
        if(energy>.55f&&grain>.48f)return code(grain>.7f?'-':'+');
        if(energy>.25f&&grain>.86f)return code('.');
        return ch;
    }
public:
    RiverLight skyLight;
    explicit SpringLight(bool forest,int lighting=2):grove(forest),lamp(lighting),
       centre(forest?.470f:.389f),ax(forest?.712f:.625f),sky(lamp==0?.39f:lamp==1?.83f:1.f){
        for(int k=0;k<=RiverLight::nz;k++)for(int i=0;i<=RiverLight::nx;i++){
            const float u=float(i)/RiverLight::nx,z=float(k)/RiverLight::nz;
            auto& wave=skyLight.waves[RiverLight::index(i,k)];
            const float clear=aperture(u,z);
            wave.aperture=clear*(lamp==1?2.97f:2.14f)+.064f;
            // Sheltered water, with short wavelets breaking up the bands.
            float strength=(grove?.82f:.95f)*(1.18f-.37f*u);
            for(auto& h:wave.basis)h*=strength;
            float cross=-34.4f*u+25.6f*z+.78f*std::sin(15*u-7.8f*z);
            wave.basis[4]+=.00093f*std::sin(cross);
            wave.basis[5]+=.00093f*std::cos(cross);
            float secondary=56.f*u+13.2f*z+.84f*std::sin(2.4f*z+32.4f*u);
            wave.basis[0]+=.00117f*std::sin(secondary);
            wave.basis[1]+=.00117f*std::cos(secondary);
        }
    }
    int lightMode()const{return lamp;}
    float slope()const{return tilt;}
    float strength()const{return sky;}
    template<class Grid> void draw(Grid& a,const Site *bed,double now){
        constexpr int W=Grid::columns,H=Grid::H;
        const double t=now*(grove?.696:.849);
        if(window.empty())placeLights(W);
        skyLight.trace(t,ax,-.053,lamp==0?.35:.92);
        caustics();
        a.optics=&skyLight;
        a.time=now;
        std::array<RiverLight::Column,W> columns;
        for(int i=0;i<W;i++)columns[i]=skyLight.column((i+.5)/W);
        Field::Scanline water,focus,wall;
        const float tx=float(RiverLight::cols-1)/W;
        const float baseSky=lamp==0?.79f:lamp==1?.86f:1.f;
        const float inv=1.f/255;
        const auto ray=RiverLight::bend({ax/std::sqrt(1+sq(ax)),1/std::sqrt(1+sq(ax)),0},0,0);
        tilt=float(ray.x/(ray.y*ar));
        for(int j=0;j<H;j++){
            float y=(j+.5f)/H;
            skyLight.shafts.row(water,y);
            skyLight.glass.row(wall,y);
            float onset=edge(grove?.55f:.492f,grove?.77f:.693f,y);
            float bankDepth=unit((y-(grove?.563f:.49f))/(grove?.439f:.515f));
            float z=.06f+.85f*(bankDepth*(1.22f-.22f*bankDepth));
            bottom.row(focus,z);
            float fade=1-.67f*y;
            const int shift=int(W*(.5f-tilt*(y-.066f)));
            const float skim=edge(.157f,.0f,y);
            const float bedExposure=baseSky*(grove?.987f:1.005f);
            const float overhead=sky*edge(1.12f,.13f,y);
            for(int i=0,k=j*W;i<W;i++,k++){
                const Site& s=bed[k];
                auto* out=&a.rgb[3*k];
                const float seed=a.grain[k],u=(i+.5f)*tx;
                a.waterDepth[k]=s.depth*.01f;
                uint8_t ch=s.glyph;
                const auto& light=window[i+shift];
                float scatter=peak(water.at(u));
                float f=.56f*light.rim+.47f*light.key;
                float sun=sky*fade*(.214f*f+1.02f*scatter);
                const float distance=edge(-1.085f,-.57f,a.waterDepth[k]);
                float terrestrial=s.tag==3?std::min(onset,distance):s.tag?1.f:0.f;
                float wr=0,wg=0,wb=0;
                if(terrestrial<1){
                    float raygap=.14f*light.key+.55f*light.rim+.09f*light.fill;
                    float face=.046f*peak(wall.at(u));
                    float glint=0;
                    if(y<.164f){
                        auto sample=skyLight.visible(columns[i],y,.15f*(seed-.5f),seed);
                        float sheen=float(sample.crest)*edge(.159f,.015f,y);
                        glint=.49f*float(sample.light)+.46f*sheen;
                        if(grainAt(k+5503)<sample.reflection*.76f)
                            ch=code(sheen>.34?'=':sheen>.117?'~':'-');
                    }
                    if(!ch && seed<.040f+.042f*sun+.053f*skim)ch=code(seed<.029f?'.':seed<.058f?',':':');
                    const float radiance=.026f+.362f*sun+.081f*overhead*raygap+face*sky+.57f*glint;
                    float haze=unit(radiance*(.965f+.052f*seed));
                    float gain=baseSky*(.872f+.091f*light.key+.027f*seed);
                    float cold=(grove?.888f:.91f)*gain;
                    wr=s.r*inv*cold+haze*(1.00f-s.r*inv*cold);
                    wg=s.g*inv*gain+haze*(1.12f-s.g*inv*gain);
                    wb=s.b*inv*gain+haze*(1.034f-s.b*inv*gain);
                    out[0]=wr;out[1]=wg;out[2]=wb;
                }
                if(terrestrial>0){
                    float far=edge(-1.08f,-.28f,a.waterDepth[k]);
                    float energy=focus.at(u);
                    float over=std::max(0.f,energy-.62f);
                    float pool=over/(.94f+over);
                    float caustic=sky*onset*(.67f+.33f*far)*pool*pool;
                    float lightSide=.86f+.105f*f+.103f*scatter;
                    float weight=bedExposure*lightSide;
                    if(s.tag==3){
                        weight*=.94f+.056f*peak(energy);
                        float flare=caustic*(.82f+.30f*seed);
                        float tint=(1.f-terrestrial);
                        out[0]=wr*tint+terrestrial*(s.r*inv*weight+.22f*flare);
                        out[1]=wg*tint+terrestrial*(s.g*inv*weight+.235f*flare);
                        out[2]=wb*tint+terrestrial*(s.b*inv*weight+.27f*flare);
                        ch=stroke(ch,1.69f*flare,seed);
                    }else{
                        const float lift=.054f*sun+.126f*caustic;
                        weight*=s.tag==2?1.17f:1.08f;
                        out[0]=s.r*inv*weight+lift*.99f;
                        out[1]=s.g*inv*weight+lift;
                        out[2]=s.b*inv*weight+lift*.88f;
                        if(s.tag==1)ch=stroke(ch,caustic*.75f,seed);
                    }
                }
                a.symbol[k]=ch;
            }
        }
        for(int i=0;i<148;i++){
            float u=grainAt(i+243),v=grainAt(i+532);
            double x=a.fract(3+u+.009*std::sin(t*.93+31*v)+t*(.0012+.0031*v));
            double y=a.fract(3+grainAt(i+3102)-t*(.004+.024*v)+.008*std::sin(.48*t+u*13));
            const int k=std::clamp(int(y*H),0,H-1)*W+std::clamp(int(x*W),0,W-1);
            if(bed[k].tag!=0)continue;
            float lit=unit(float(skyLight.shafts.at(x,y))+.14f);
            float v1=lit*edge(.01f,.18f,y)*edge(.7f,.52f,y)*(.07f+.41f*v);
            if(v1<.045f)continue;
            a.rgb[3*k]+=.87f*v1;a.rgb[3*k+1]+=v1;a.rgb[3*k+2]+=.91f*v1;
            a.symbol[k]=code(v>.93f?'o':'.');
        }
        a.rootedFoliage({bed},baseSky*(grove?1.35f:1.29f),true);
        for(auto& q:a.wakes){
            double age=now-q.born;
            if(age<0||age>.74)continue;
            double reach=(.028+.135*age);
            for(int i=0;i<90;++i){
                double angle=(i*.61803399+age*.056)*tau;
                double x=q.x+reach*std::cos(angle)/ar,y=q.y+reach*std::sin(angle)*.48-.029*age;
                if(x<0||x>=1||y<0||y>=1)continue;
                int k=int(y*H)*W+int(x*W);
                float power=q.strength*edge(0.,.076f,age)*edge(.734f,.24f,age)*a.grain[k]*.22f;
                a.rgb[3*k]+=power;a.rgb[3*k+1]+=power;a.rgb[3*k+2]+=power;
                if(power>.075f)a.symbol[k]=code('~');
            }
        }
    }
};
}
