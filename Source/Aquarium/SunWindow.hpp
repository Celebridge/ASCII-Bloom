#pragma once
#include "RiverLight.hpp"
#include <array>
#include <memory>
#include <vector>
namespace aquarium {

class SunWindow {
    struct Profile {
        unsigned lift,day,key; // bounce, sky, warm glints
        float fill,soft,offset,wide,sand,volume;
    };
    static constexpr Profile palettes[]={
        {0xe06228,0x51919f,0xffcb68, .48f,.64f,.53f,.131f,1.23f,1.07f}, // amber
        {0x6ea655,0x21c8d4,0xfcf5af, .64f,.75f,.553f,.175f,1.48f,1.33f}, // shallow
        {0x51a22b,0x23bfaa,0xd4fc8d, .51f,.61f,.590f,.152f,1.30f,.99f}, // plants
        {0x747878,0x91a8b7,0xfffdf6, .36f,.38f,.493f,.151f,1.32f,.36f}, // silver
        {0x7495aa,0x93c1ce,0xc7f3ff, .38f,.38f,.515f,.119f,1.21f,.70f},
        {0x639778,0x419fe9,0xfff4d1, .44f,.53f,.57f,.164f,1.10f,.98f}, // iwagumi
        {0xa4592e,0xf9994c,0xffdd71, .41f,.55f,.664f,.121f,1.41f,.99f}, // canopy
        {0x265e99,0x0bc8f3,0x97f9e6, .27f,.36f,.402f,.15f,1.16f,.73f}, // lagoon
        {0x16306c,0x0883ff,0x5ed0fa, .39f,.4f,.695f,.13f,1.24f,.91f}, // slope
        {0x34ad79,0x12daca,0xdeffb6, .43f,.53f,.538f,.183f,1.21f,.91f}, // seagrass
    };
    struct Tone {float x,y,z;
        Tone operator*(float k)const{return {x*k,y*k,z*k};}
        Tone operator+(Tone a)const{return {x+a.x,y+a.y,z+a.z};}};
    static inline Tone rgb(unsigned v){return Tone{float(v>>16),float((v>>8)&255),float(v&255)}*(1.f/255.f);}
    struct Grade{
        Tone sky;
        float power;
    };
    std::vector<Grade> colours;
    int last=-1;
    const Profile *paint=nullptr;
    Tone source{},bounce{},top{};
    static inline float bell(float a){
        // A finite, feathered aperture with soft falloff.
        float sum=1+.25f*a*a;return 1/(sum*sum*sum*sum);
    }
    static inline float shape(float x){x=std::clamp(x,.0f,1.f);return x*x*(3-2*x);}
    static inline float roll(float n){
        float over=std::max(0.f,n-.77f);
        return n-over*(over/(.23f+over));
    }
public:
    void ensure(int raw,int w,int h){
        // The cape and the coral channel share the established marine windows.
        const int id=raw==20?8:raw==21?7:std::clamp(raw,0,9);
        if(last==id&&colours.size()==size_t(w*h))return;
        last=id;paint=&palettes[id];
        source=rgb(paint->key);
        top=rgb(paint->day);
        bounce=rgb(paint->lift);
        bool spot=id==0||id==6||id==8||id==3;
        bool silver=id==3;
        bool open=id==1||id==2||id==5||id==9;
        float diffusion=spot?.83f:1.1f;
        float main=paint->offset;
        float span=paint->wide*(spot?.505f:1.f);
        float focus=spot?.43f:.247f;
        const float slope=.225;
        colours.resize(w*h);
        std::vector<float> window(w+h);
        for(int x=0;x<w+h;x++){
            float q=(x+.5f)/w;
            window[x]=.71f+.26f*sin(q*48+id*.44)+.189f*cos(q*108+.52)+.119f*sin(q*191+.41);
        }
        for(int j=0;j<h;j++){
            const float v=(j+.5f)/h;
            float overhead=bell((v-.035f)/.328f);
            float rim=bell((v-.044f)/.074f);
            float reflect=bell((v-.696f)/.192f);
            float milky=bell((v-.61f)/.151f);
            float slopeX=(v-.044f)*slope;
            float sunTop=.15f+.85f*(1-.83f*v)*(1-.52f*v);
            float soften=shape((v-.063f)*3);
            float bounceUp=reflect*paint->soft*.20f;
            float end=shape((v-.7f)*3.f);
            float zenith=1-.34f*v-.41f*v*v;
            float amount=paint->fill*diffusion;
            float inclination=1.f/(span+(.078f+.038f*open)*v);
            int stencil=int(v*slope*w);
            for(int i=0,k=j*w;i<w;i++,k++){
                float x=(i+.5f)/w,u=x+slopeX;
                float ambient=.56f+.44f*bell((x-.513f)/.428f);
                float full=bell((u-main)*inclination);
                float steep=bell((u-main+.022f)/(.028f+.07f*v));
                float next=bell((u-main+.29f)/(.054f+.121f*v))*.63f;
                float minor=bell((u-main-.252f)/(.068f+.15f*v))*.72f;
                float alcove=bell((u-main-.044f)/.192f);
                float cloud=std::min(1.f,.89f*full+.37f*next+.48f*minor+.33f*alcove);
                float arc=full+.84f*next+.62f*minor;
                float shard=window[stencil+i];
                float modulation=.19f+.81f*shard;
                float far=(.71f+.31f*overhead)*ambient;
                float rough=std::clamp(.72f+.20f*alcove+.24f*shard,.76f,1.09f);
                float direct=paint->volume*focus*sunTop*modulation*(.84f*arc+.38f*steep+.12f*cloud);
                float flicker=shape((1-v)*1.9f)*(.4f+.6f*alcove);
                float depth=ambient*(.12f+.88f*(1-end));
                float haze=amount*far*(.93f-.46f*v)*(.73f+.41f*cloud);
                float warm=bounceUp*depth+.07f*milky+.061f*shard*rim;
                float halo=(.076f+.011f*spot)*overhead*alcove;
                Tone sky=top*(haze*rough+.095f*rim*cloud)+source*(direct+halo+.027f*flicker)+bounce*warm;
                float landing=.62f*arc+.24f*full*modulation+.24f*cloud+.08f*alcove;
                float power=std::min(1.39f,landing*(.78f+.22f*soften));
                if(id==6)sky=sky*(.66f+.31f*alcove+.24f*full);
                if(silver)sky=sky*(.61f+.11f*zenith);
                colours[k]={sky,power};
            }
        }
    }
    float leafExposure()const{return last==2?1.26f:last==5?1.11f:last==9?1.22f:1.1f;}
    inline float silver(int k,float v,int tag,float dust)const{
        const auto& g=colours[k];
        if(!tag){
            v=.85f*v+g.sky.y*(.49f+.037f*dust);
        }else{
            v=v*(1.27f+.16f*g.power)+.011f+.022f*g.power;
        }
        return roll(v);
    }
    inline void tintWater(int k,float* a,float beam,float glass,float grain,float y)const{
        const auto& g=colours[k];
        float etch=.984f+.030f*grain;
        float calm=last==1?.30f:last==0?.84f:1.f;
        float extra=calm*(beam*.145f+.029f*glass)*(.93f-.63f*y)*paint->volume;
        const float retain=last==7?.84f:last==1?.94f:last==5?.87f:.91f;
        Tone base{a[0],a[1],a[2]};
        const Tone lit=base*retain+g.sky*etch+source*extra;
        a[0]=roll(lit.x);a[1]=roll(lit.y);a[2]=roll(lit.z);
    }

    template<bool Bed> inline void tintGround(int k,int tag,float* a,float beam,float caustic,
                                                float grain,float z)const{
        const auto& g=colours[k];
        float etch=.984f+.030f*grain;
        float back=std::clamp(.34f-.59f*z,0.f,.92f);
        constexpr float spec=Bed?.46f:.12f;
        float fleck=caustic*spec*(.57f+.50f*grain);
        float light=std::min(1.86f,paint->sand+.174f*g.power+.091f*beam+fleck);
        Tone diffuse=top*(.025f+.083f*back)+source*((.03f+.07f*g.power+fleck*.36f)*etch);
        if constexpr(!Bed)diffuse=diffuse*(.57f+.29f*back);
        if(tag==2)light*=1.034f;
        if(last==0||last==6)diffuse=diffuse*.75f;
        const Tone lit=Tone{a[0]*light,a[1]*light,a[2]*light}+diffuse;
        a[0]=roll(lit.x);a[1]=roll(lit.y);a[2]=roll(lit.z);
    }
};
}
