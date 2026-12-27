#pragma once
#include "Betta.hpp"
#include <memory>
// Match the scatter in the water and the silver edges of translucent fins.
namespace gallery {
using namespace fin;
using Beam = aquarium::RiverLight;
struct House {
    int w,h,theme,mode;
    std::unique_ptr<Beam> light;
    std::vector<unsigned char> tag;
    std::vector<uint8_t> pulp;
    bool day=false;
    V air,shine;
    House(int W,int H,int style,int look):w(W),h(H),theme(style),mode(look){
        day=look==2;tag.resize(w*h);
        if(theme<0)return;
        float xshift=theme==2?.116f:theme==1?.082f:.072f;
        light=std::make_unique<Beam>(xshift,1.08);
        air=theme==0?rgb(0x4ad3c5):theme==1?rgb(0x4887bf):rgb(0x41c0fa);
        shine=theme==0?rgb(0xb7fff4):theme==1?rgb(0xffca84):rgb(0x99eaff);
        if(day){air=mix(air,rgb(0x86d4de),.13f);shine=mix(shine,rgb(0xfeffe7),.32f);}
        for(int iz=0;iz<=Beam::nz;iz++)for(int ix=0;ix<=Beam::nx;ix++){
            float x=float(ix)/Beam::nx,z=float(iz)/Beam::nz;
            auto &a=light->waves[Beam::index(ix,iz)];
            auto bell=[](float q){return std::exp(-q*q);};
            float aperture=bell((x-.625f-.023f*z)/.062f)*bell((z-.56f)/.27f)
                          +.51f*bell((x-.31f+.071f*z)/.071f)*bell((z-.46f)/.31f)
                          +.74f*bell((x-.929f)/.067f)*bell((z-.55f)/.36f);
            float scatter=.41f+.21f*sin(x*49.4f+.31f*z)+.15f*cos(x*117-3*z)+.10f*sin(x*157+.84f);
            float daylight=(.7f+.5f*bell((x-.592f)/.22f))*(.35f+.78f*bell((z-.47f)/.38f));
            float shafts=day?daylight*(.40f+scatter):mode==0?.23f*daylight:aperture*(.72f+scatter);
            a.aperture=.44f*a.aperture+shafts*1.27f;
            for(float& height:a.basis)height*=day?.79f:.63f;
        }
        pulp.resize(w*h);
    }
    static float bell(float q){return std::exp(-q*q);}
    void develop(uint8_t *card){
        if(theme<0)return;
        for(int i=0;i<w*h;i++){
            float x=((i%w)+.5f)/w,y=(float(i/w)+.5f)/h;
            int material=tag[i];
            uint8_t* pix=card+4*i;
            float grain=noise(i,313);
            V c=V{float(pix[1]),float(pix[2]),float(pix[3])}*(1/255.f);
            float rim=.75f+.25f*bell((x-.49f)/.39f);
            // Natural, stationary aperture. Intensity only changes in the surface solver.
            float side=bell((x+.21f*y-.262f)/(.055f+.126f*y))*.61f+bell((x+.19f*y-.928f)/(.07f+.088f*y))*.64f;
            float key=bell((x+.212f*y-.646f)/(.041f+.111f*y));
            float away=bell((x+.234f*y-.651f)/(.197f+.37f*y));
            float veil=(.94f-.58f*y)*rim;
            float sky=bell(y/.403f);
            float glass=.86f+.14f*bell((x-.51f)/.37f);
            float grainy=.984f+.032f*grain;
            float top=1-.89f*smooth(.41f,.93f,y);
            float ambient=day?.53f:mode==0?.30f:.337f;
            float keyGain=day?.175f:mode==0?.10f:.345f;
            float curtains=.44f+(.29f*sin((x+.225f*y)*125.f+1.49f))+(.187f*sin((x+.219f*y)*245.f+2.9f));
            float beams=keyGain*(key+.66f*side)*(.83f-.52f*y)*(.77f*curtains+.68f);
            if(material==0||material==2){
                V tint=air;
                float density=ambient*glass*(.78f+.32f*sky)*(.97f-.54f*y);
                V f0=theme==1?rgb(0x9c6f60):theme==2?rgb(0xe2f4c7):rgb(0xb5d8be);
                c=c*(day?1.13f:1.05f)+tint*(density*grainy)+f0*(.053f*bell((y-.699f)/.19f)*(.63f+.61f*away));
                c=c+shine*(beams*grainy+.033f*top*away);
                if(day)c=c+shine*(.096f*sky*glass+.037f*side);
                if(material==2)c=c+shine*(.067f*veil*glass*smooth(.145f,.091f,y));
                if(!pix[0]){
                    float val=noise(i/w,129),q=noise(i,133);
                    float brush=.037f+.078f*cloud(x*11,y*15)+.075f*sky;
                    if(q<brush)pix[0]=(val>.8f&&q<.049f?'-':q<.073f?',':'.')-32;
                }
            }else if(material==1){
                float shadow=bell((y-.874f)/.09f);
                float abyss=(.46f+.54f*rim)*(.97f-.52f*smooth(.84f,.996f,y));
                V farwall=c*(day?1.09f:1.02f)+air*((day?.22f:.139f)*glass)+shine*(beams*.88f)+rgb(0xbadacd)*.032f;
                c=c*(1.36f+.65f*day+.19f*shadow)+air*((.154f+.133f*day)*abyss*grainy);
                c=c+shine*(.44f*(key+.76f*side)*abyss*(.53f+shadow*.38f)*(.95f+.09f*grain));
                c=mix(farwall,c,smooth(.69f,.831f,y));
            }else{
                bool rough=material==4||material==6,leaf=material==7||material==8;
                float grazing=std::min(1.f,.63f+.74f*side+.55f*key);
                float exposure=(rough?1.54f:leaf?1.45f:1.28f)+.28f*day+.33f*grazing;
                c=c*exposure+air*((.044f+.023f*day)*(.8f+veil));
                c=c+shine*(.054f*grazing*sat(c.mean()*1.8f));
                if(leaf)c=c*V{1.1f,1.176f,.94f};
            }
            // Compress very light highlights without tinting saturated pigments.
            if(c.hi()>.74f)c=c*((.74f+.26f*(1-std::exp(-3.65f*(c.hi()-.74f))))/c.hi());
            pix[1]=u8(c.x);pix[2]=u8(c.y);pix[3]=u8(c.z);
            pulp[i]=uint8_t(grain*255);
        }
    }
    void scatter(double time,uint8_t *display){
        if(theme<0)return;
        light->trace(time*(day?.64f:.46f));
        constexpr int nx=Beam::cols;
        const float span=(nx-1.f)/w;
        Beam::Field::Scanline shafts,glass,bed;
        auto add=[](uint8_t *p,float val,V c){
            p[1]=std::min(int(p[1]+val*c.x+.5f),255);p[2]=std::min(int(p[2]+val*c.y+.5f),255);p[3]=std::min(int(p[3]+val*c.z+.5f),255);
        };
        for(int j=0;j<h;j++){
            float y=(j+.5f)/h;
            light->shafts.row(shafts,y);
            light->glass.row(glass,y);
            float floorY=sat((y-.706f)*3.39f);
            light->floor.row(bed,floorY);
            float power=(.27f+.73f*smooth(.012f,.146f,y))*(1-.837f*y);
            float bounce=1.f-.69f*smooth(.84f,1.f,y);
            float floorFlow=.64f+.22f*sin(149*y-.77f*time)+.15f*sin(377*y+time*.39f);
            for(int i=0;i<w;i++){
                int k=j*w+i;uint8_t *d=display+4*k;
                float xs=(i+.5f)*span,rough=pulp[k]/255.f;
                float shineHere=shafts.at(xs);
                float beam=shineHere/(.81f+.51f*shineHere);
                float val=0;
                if(tag[k]==0||tag[k]==2){
                    val=power*(61*beam+7.2f*std::min(1.f,glass.at(xs)))*(.95f+.1f*rough);
                    if(y<.129f && (i%2==0)){
                        auto x=(i+.5f)/w;
                        auto view=light->visible(light->column(x),y*1.05f,rough-.5f,rough);
                        float v=std::min(1.,view.light)*78;
                        if(view.crest>.18f&&rough<view.reflection*.67)d[0]=(rough>.32f?'=':'~')-32;
                        if(i+1<w)add(d+4,v,shine);
                        val+=v;
                    }
                }else if(tag[k]==1){
                    float damp=smooth(.692f,.778f,y);
                    val=(53.f*std::min(bed.at(xs),2.65f)*bounce*(.50f+.74f*rough)+14.f*beam)*floorFlow*damp+power*61*beam*(1-damp);
                }else val=beam*14.f*sat(d[2]/118.f);
                add(d,val,shine);
            }
        }
        for(int i=0;i<123;i++){
            float weight=noise(i,251);
            float x=noise(i,253)+.013f*cos(time*.51f+31*weight);
            double travel=2+noise(i,255)-time*(.009f+.017f*weight);
            float y=travel-std::floor(travel);
            if(x<=0||x>=1||y<.059f||y>.827f)continue;
            int k=std::min(w-1,int(x*w))+std::min(h-1,int(y*h))*w;
            float brightness=(.22f+std::min(1.,light->shafts.at(x,y)))*(.52f+.48f*weight);
            brightness*=smooth(.059f,.22f,y)*smooth(.827f,.58f,y);
            if(tag[k]!=0||brightness<.22f)continue;
            uint8_t *d=display+k*4;
            d[0]=(weight<.88f?'.':'o')-32;
            add(d,brightness*78,shine);
        }

    }
};
}
