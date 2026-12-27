#pragma once
// Gallery: an independent study in what one letter can carry.
// All distances are in snout-to-peduncle lengths. Nothing is sampled from a photo.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <cassert>
#include "../RiverLight.hpp"
#include <cstdlib>
namespace fin {
using std::sin; using std::cos;
constexpr float pi=3.14159265359f, tau=2*pi;
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float mix(float a,float b,float t){return a+t*(b-a);}
inline float smooth(float a,float b,float x){float t=sat((x-a)/(b-a));return t*t*(3-2*t);}
inline float sq(float a){return a*a;}
inline float spike(float x,float w){float q=x/w;return 1.f/(1+q*q);}
inline float fpart(float a){return a-std::floor(a);}
inline float noise(int x,int y=1){uint32_t n=uint32_t(x)*3239843u+uint32_t(y)*6210781u+2179u;n=(n^(n>>15))*0xd168aaadu;n=(n^(n>>11))*0xaf723597u;return float(n^(n>>13))*2.32830644e-10f;}
inline float cloud(float x,float y){int i=int(floor(x)),j=int(floor(y));float u=smooth(0,1,x-i),v=smooth(0,1,y-j);return mix(mix(noise(i,j),noise(i+1,j),u),mix(noise(i,j+1),noise(i+1,j+1),u),v);}
inline float islands(float x, float y){return .60*cloud(x,y)+.26*cloud(x*2.1f-4,y*2.1f+37)+.14*cloud(5.1f*x,5.1f*y);}
struct V{
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float b)const{return {x*b,y*b,z*b};}
    V operator*(V b)const{return {x*b.x,y*b.y,z*b.z};}
    V operator/(float b)const{return *this*(1/b);}
    float mean()const{return .263f*x+.58f*y+.157f*z;}
    float hi()const{return std::max({x,y,z});}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    V unit()const{return *this*(1/std::sqrt(.00000001f+dot(*this)));}
};
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline V rgb(uint32_t x){return V{float(x>>16),float((x>>8)&255),float(x&255)}*(1.f/255.f);}
inline int u8(float x){return std::clamp(int(x*255+.5f),0,255);}
template<int n> float curve(float x,const float (&q)[n]){
    float f=sat(x)*(n-1);int k=std::min(n-2,int(f));
    const float a=q[k==0?0:k-1],b=q[k],c=q[k+1],d=q[std::min(k+2,n-1)];f-=k;
    return b+.5f*f*((c-a)+f*(2*a-5*b+4*c-d+f*(3*(b-c)-a+d)));
}
enum Kind{Moon,Rose,Dumbo,Galaxy,Fork,Round,Crown,Silk};
enum Part{Caudal,Dorsal,Anal,Arm,Stream,Body};
struct Node {V p;float u,v;};
#if defined(PHYSICAL_PROBE)
void record(Part surface,const std::vector<Node>& mesh,int nu,int nv);
#endif
struct Wet {
    V rgb; float opacity;
    float shine;
};
struct Image {
    int w=0,h=0;
    std::vector<Wet> list;
    template<class F> void make(int m,int n,const F& callback){
        w=m;h=n;list.resize((w+1)*(h+1));
        for(int j=0;j<=n;j++)for(int i=0;i<=m;i++)list[j*(w+1)+i]=callback(float(i)/w,float(j)/h);
    }
    inline Wet at(float u,float v)const{
        float a=sat(u)*w,b=sat(v)*h;
        int i=std::min(int(a),w-1),j=std::min(int(b),h-1);a-=i;b-=j;
        const Wet *p=&list[j*(w+1)+i],*q=p+(w+1);
        V c=mix(mix(p[0].rgb,p[1].rgb,a),mix(q[0].rgb,q[1].rgb,a),b);
        const Wet& nearest=p[(b>=.5f)*(w+1)+(a>=.5f)];
        return {c,nearest.opacity,nearest.shine};
    }
};
struct Coat {
    Kind kind;
    bool native,frill,compact;
    float extent;
    Image sheets[6];
    explicit Coat(Kind k):kind(k),native(k==Fork||k==Round),frill(k==Rose),compact(k==Galaxy||native){
        extent=k==Galaxy?1.33:k==Fork?1.61:k==Round?1.38:k==Dumbo?1.42:k==Crown?1.69:k==Rose?1.76:1.66;
        sheets[Body].make(474,196,[this](float s,float v){return scales(s,v*2-1);});
        for(int i=0;i<Body;i++)sheets[i].make(i==Stream?48:i==Arm?148:360,i==Stream?108:132,
               [this,i](float u,float r){return weft(Part(i),u,r);});
    }
    static float contourTop(float t){
        constexpr float top[]={-.034f,-.070f,-.111f,-.138f,-.158f,-.168f,-.166f,-.146f,-.126f,-.104f,-.09f,-.076f,-.066f};
        return curve(t,top);
    }
    static float contourBase(float t){
        constexpr float low[]={-.015f,.067f,.117f,.146f,.15f,.145f,.132f,.118f,.104f,.089f,.079f,.069f,.066f};
        return curve(t,low);
    }
    float thickness(float s)const{
        constexpr float girth[]={.003f,.063f,.088f,.096f,.1f,.093f,.086f,.075f,.059f,.044f,.03f,.021f,.013f};
        return curve(s,girth)*(kind==Galaxy?1.08f:native?.91f:1.f);
    }
    float height(float s,float d)const{
        float h=mix(contourTop(s),contourBase(s),d*.5f+.5f);
        return h*(native?1.12f:(kind==Galaxy?1.08f:1.f));
    }
    Wet scales(float x,float v)const{
        const float y=height(x,v);
        const float row=y*28.f+.98f*sin(4*x+.4f)+.6f*sq(v);
        const int j=int(floor(row));
        float col=x*31+(j&1)*.5f+.16f*sin(3.4f*row*.16f)+.6f*sq(v);
        const int i=int(floor(col));
        float seed=noise(i+1022,j+45),seed2=noise(i+312,j+912);
        float a=fpart(col),b=fpart(row)-.5f;
        float crest=a+1.12f*b*b, edge=fpart(crest);
        float dark=.55f*(1-smooth(.01f,.22f,edge))+.17f*smooth(.93f,1,edge);
        float gleam=spike(edge-.748f,.115f)*spike(b+.1f,.32f)*.52f;
        float gill=.305f-.067f*sq((y+.003f)/.139f)+.018f*sin(24.f*y);
        float scales=smooth(gill-.02f,gill+.032f,x);
        float face=smooth(.35f,.1f,x);
        V ground,light;
        float lustre=1.f;
        if(kind==Moon||kind==Crown){
            ground=mix(rgb(0x071632),rgb(kind==Moon?0x105d94:0x123446),smooth(-.7f,-.18f,v));
            ground=mix(ground,rgb(0x09143b),smooth(.19f,.98f,v));
            ground=mix(ground,rgb(0x182849),face);
            light=kind==Moon?mix(rgb(0x237ddb),rgb(0x44f8f4),sat(.57f-.36f*v+.24f*sin(8*x)+.37f*(seed2-.5f))):rgb(0x42d5c6);
            if(kind==Crown)ground=mix(ground,rgb(0x692334),smooth(.65f,.94f,seed)*scales);
        }else if(kind==Dumbo){
            ground=mix(rgb(0x33254f),rgb(0x40358b),smooth(-1,-.21f,v));
            ground=mix(ground,rgb(0x2a2359),smooth(.16f,1,v));
            ground=mix(ground,rgb(0x915074),face*.41f);
            light=mix(rgb(0x62ceeb),rgb(0xffccb8),sat(.3f+.32f*sin(5*x)+seed*.43f));
        }else if(kind==Galaxy){
            float p=islands(x*8+6,10*y-12),q=islands(x*9,9*y+4);
            ground=mix(rgb(0xffb123),rgb(0xd52611),smooth(.225f,.54f,q));
            ground=mix(ground,rgb(0xfbe5c9),smooth(.44f,.53f,p));
            ground=mix(ground,rgb(0x170f1c),smooth(.59f,.66f,q-.04f*seed2));
            if(seed>.69f&&p>.34f&&x>.23f)ground=mix(ground,rgb(0x168eb5),.87f);
            light=seed2>.46f?rgb(0xa0ffff):rgb(0x66bbef);
            lustre=.19f+1.41f*smooth(.52f,.7f,seed);
        }else if(native){
            if(kind==Fork){
                float band=cos((x-.32f)*tau*10.7f-.41f*v+.38f*sin(x*15+3*v));
                ground=mix(rgb(0x1591ac),rgb(0xf85626),smooth(-.50f,.20f,band));
                ground=mix(ground,rgb(0x4b5379),face);ground=mix(ground,rgb(0x123348),smooth(-.47f,-1.f,v)*.82f);
                light=band>0?rgb(0xff7c3f):rgb(0x41d3ef);lustre=.48f;
            }else{
                ground=mix(rgb(0x493e24),rgb(0xa87b40),smooth(-.7f,.51f,v));lustre=.34f;
                ground=ground*(.83f+.15f*cos(x*57.f-v));
                light=seed>.68f?rgb(0x32ceb7):rgb(0xeaad65);
            }
        }else{
            ground=mix(rgb(kind==Rose?0xd39a9e:0xccb284),rgb(kind==Rose?0xfffff2:0xf6eee4),.55f*spike(v+.4f,.56f)+seed*.19f);
            ground=mix(ground,rgb(0x803845),smooth(.49f,.98f,v)*.64f);
            ground=mix(ground,rgb(0xac3745),face*.49f);
            light=kind==Rose?rgb(0xffebed):rgb(0xffdfa9);
            lustre=.54f;
            if(kind==Rose)ground=mix(ground,rgb(0xc52c50),smooth(.62f,.74f,islands(x*6+7,y*13)));
        }
        V c=ground*(1+scales*(.32f*(seed-.53f)-dark+gleam));
        c=c+light*(.39f*scales*gleam); c=c+light*(.13f*spike(v+.88f,.17f)*face);
        float gl=scales*lustre*(.22f+.78f*seed+.23f*gleam)*(1-dark);
        // A dark inner seam, a blue rim and a second, thinner operculum.
        float g=smooth(-.125f,-.055f,y)*smooth(.152f,.097f,y);
        c=mix(c,rgb(0x090d1b),g*spike(x-gill,.012f)*.94f);
        c=c+light*(g*.60f*spike(x-gill+.018f,.008f));
        if(x<gill){
            float spot=spike(x-.221f,.052f)*spike(y-.036f,.051f);
            c=mix(c,light,(.36f+.4f*seed)*spot);
            c=c+light*(.38f*spike((x-gill+.064f)-.023f*sin(y*28),.009f)*g);
            if(native){
                float d=sqrt(sq((x-.247f)/.031f)+sq((y-.008f)/.039f));
                c=mix(c,rgb(0x94dbc1),smooth(1.46f,1.02f,d));
                c=mix(c,rgb(0x07263a),smooth(1.1f,.86f,d));
            }
        }
        float mouth=-.027f+.26f*x-.003f*cos(52*x);
        float lips=spike(y-mouth,.0055f)*smooth(.113f,.04f,x);
        c=mix(c,rgb(0x100e1d),.94f*lips);
        c=c+V{.31,.225,.165}*(spike(y-mouth+.011f,.006f)*smooth(.069f,.016f,x));
        c=mix(c,rgb(0x05091a),.79f*spike(x-.057f,.007f)*spike(y+.048f,.007f));
        // Save the pearlescent scale colour separately by folding it into local spectrum.
        return {c+light*(gl*.22f),1,gl};
    }


    Wet weft(Part p,float u,float r)const{
        float rays=(p==Caudal?(kind==Crown?21:kind==Rose?21:kind==Round?14:17):p==Arm?12:p==Stream?3:p==Dorsal?11:17);
        float k=u*rays+.14f*sin(14*u+1.3f*r)+.092f*sin(17*u+4.4f*r+p)+.06f*sin(39*u+9*r);
        float scallop=0.5f-0.5f*cos(k*tau);
        float thread=spike(fpart(k+.5f)-.5f,.13f);
        float branches=spike(fpart(2*k+.5f)-.5f,.128f)*smooth(.14f,.63f,r);
        float filaments=spike(fpart(4*k+.5f)-.5f,.15f)*smooth(.5f,.74f,r);
        float flake=noise(int(k*4),int(16*r));
        float v=sin(14*u+1.72f*p+1.7f*r)+.48f*sin(38*u+2.1f*r);
        float hue=cloud(21*u+14*p,r*3.4f)+.19f*v;
        float stip=cloud(32*u+1+p,r*20);
        float tips=smooth(.68f,.99f,r);
        float petal=smooth(.34f,.91f,r);
        float border=r+.038f*v+.052f*(hue-.5f)-.020f*scallop;
        const float raytone=thread+.55f*branches+.26f*filaments;
        float shine=.38f*raytone+.2f*spike(r-.67f,.13f)+.06f;
        V c,threadColor;
        float opacity=.86f+.115f*thread-.18f*tips;
        if(kind==Moon){
            c=mix(rgb(0x212973),rgb(0x149ac5),smooth(.08f,.48f,r));
            c=mix(c,rgb(0xe0223d),smooth(.27f,.51f,border+.21f*hue));
            c=mix(c,rgb(0x193ba6),.83f*smooth(.22f,.56f,r)*smooth(.23f,.64f,hue));
            c=mix(c,rgb(0xe2f3ef),smooth(.685f,.861f,border-.054f*scallop));
            threadColor=mix(rgb(0x4ac7ff),rgb(0xfcf7d5),smooth(.33f,.94f,r));
            if(p==Anal)c=mix(c,rgb(0xbc1931),.76f*smooth(.79f,.42f,r));
        }else if(kind==Rose){
            c=mix(rgb(0xdadbf8),rgb(0xc01535),smooth(.024f,.405f,r+.151f*(1-scallop)));
            c=mix(c,rgb(0xc10e53),.55f*smooth(.1f,.85f,hue)*petal);
            c=mix(c,rgb(0xee6981),.63f*smooth(.43f,.83f,border));
            c=mix(c,rgb(0xffecdb),smooth(.695f,.91f,border+.072f*hue));
            c=mix(c,rgb(0xf791ab),tips*.32f);
            threadColor=rgb(0xffc5b5);shine*=.78f;
            opacity=.92f+.075f*thread-.14f*tips;
        }else if(kind==Dumbo){
            c=mix(rgb(0x37224a),rgb(0x6766c8),smooth(0,.68f,r));
            c=mix(c,rgb(0xc0a1ed),smooth(.17f,.74f,border)*.71f);
            c=mix(c,rgb(0xeffffb),smooth(.642f,.88f,border));
            threadColor=rgb(0xb2ebff);opacity-=.09f*tips;
        }else if(kind==Galaxy){
            c=mix(rgb(0xe33518),rgb(0xff9b1f),smooth(.2f,.55f,hue));
            c=mix(c,rgb(0xfbdfc1),smooth(.57f,.7f,hue+.18f*sin(11*u+p)));
            c=mix(c,rgb(0x1c141d),smooth(.56f,.76f,cloud(u*9,3*r+p)+.13f*cos(46*u+r*18)));
            c=mix(c,rgb(0x015087),.87f*smooth(.55f,.7f,stip)*smooth(.39f,.7f,r));
            threadColor=rgb(0xffdda0);opacity=.97f-.28f*tips;
        }else if(native){
            if(kind==Fork){
                c=mix(rgb(0xd7452a),rgb(0xff5823),smooth(.13f,.75f,r));
                if(p!=Caudal)c=mix(rgb(0x237387),rgb(0x1b4296),smooth(.09f,.9f,border));
                c=mix(c,rgb(0x38d3c8),smooth(.8f,.95f,r)*(p==Caudal?.21f:.79f));
                threadColor=p==Caudal?rgb(0xffb060):rgb(0x42d2fc);
            }else{
                c=mix(rgb(0x472b22),rgb(0x6f351d),smooth(.07f,.92f,r));
                c=mix(c,rgb(0x165d71),.65f*smooth(.80f,1,r));
                threadColor=rgb(0xd9ae5a);
            }
            float d=sq(fpart(k+.36f)-.5f)+sq(fpart(8*r+.73f*sin(17*u))-.5f);
            if(p==Caudal)c=mix(c,kind==Round?rgb(0x6dffe6):rgb(0xa82b15),smooth(.112f,.017f,d)*smooth(.11f,.26f,r)*smooth(.99f,.86f,r));
            shine*=.53f;
        }else if(kind==Crown){
            c=mix(rgb(0x1e2633),rgb(0x831416),smooth(.17f,.6f,r));
            c=mix(c,rgb(0x00575a),smooth(.16f,.66f,hue)*.94f);threadColor=rgb(0x59f7d9);
            if(p==Caudal||p==Anal||p==Dorsal){
                float spikes=(p==Caudal?19.f:p==Dorsal?10.f:15.f);
                float n=spike(fpart(u*spikes)-.5f,.119f);
                float branch=spike(fpart(u*spikes*2.f)-.5f,.094f);
                float ridge=smooth(.25f,.66f,r);
                c=mix(c,mix(rgb(0x062930),rgb(0x28cfbd),n),.87f*ridge);
                c=mix(c,rgb(0xff7637),smooth(.53f,.95f,r)*(.44f+.55f*sin(7.3f*u)));
                threadColor=rgb(0x49e9db);
                opacity=.81f+.15f*n;
                shine+=.36f*n+.057f*branch;
            }
        }else{
            c=mix(rgb(0x8b251b),rgb(0xee1323),smooth(.1f,.42f,border));
            c=mix(c,rgb(0xfc4720),.37f*smooth(.26f,.61f,hue));
            c=mix(c,rgb(0xff8537),.39f*smooth(.83f,1,r));
            threadColor=rgb(0xff6936);shine*=.58f;
        }
        if(p==Arm){
            if(kind==Dumbo){
                c=mix(rgb(0x50317c),rgb(0xfffff1),smooth(.02f,.52f,r));
                c=mix(c,rgb(0xb4c6ff),.67f*scallop);
                opacity=.69f+thread*.25f+.22f*smooth(.04f,.55f,r);
                threadColor=rgb(0xfffaff);
            }else{c=mix(c,rgb(0xd7fffc),.49f);opacity=.18f+.23f*thread+.076f*(1-r);}
            shine*=.44f;
        }else if(p==Stream){
            c=mix(c,rgb(native?0xff4c27:kind==Dumbo?0xa79dd1:0xb40c24),.62f);
            c=mix(c,rgb(0xfffae5),smooth(.71f,.84f,r));opacity=.99f;
        }
        float broad=(1.f-cos(tau*(k*.47f+.13f*sin(13*u+2*r))));
        float shade=.89f+.14f*cos(k*tau+.81f)+.117f*v+.07f*flake-.125f*broad;
        shade+=.09f*petal*sin(5*u+27*r+3*scallop);
        c=c*shade+threadColor*(raytone*(kind==Rose?.222f:native?.135f:.243f));
        if((p==Caudal||p==Anal||p==Dorsal)&&!native&&kind!=Galaxy){
            float band=spike(fpart(k*.48f+.35f+.075f*sin(13*u+r*1.9f))-.5f,.18f);
            c=c*(.97f+.15f*band-.28f*spike(fpart(k*.49f+.28f)-.5f,.12f));
            c=c+threadColor*(.12f*band+.096f*raytone);
        }
        if(p!=Arm)c=c*(.74f+.33f*smooth(.013f,.38f,r));
        c=mix(c,threadColor,smooth(.964f,1,r)*(.2f+.19f*thread));
        return {c,sat(opacity),shine};
    }
};

// A single bone chain drives all membranes. A crossed fin hides behind the other fin.
struct Action {
    double time=0;
    float centreX=.5,centreY=.45,size=.218,yaw=0,pitch=0,bank=0,spread=1,motion=.32f;
    float beat=0,drift=0;
};
inline Action portrait(float seconds,Kind k,float frac){
    Action p;
    p.time=seconds;p.size=frac;p.beat=.83f+seconds*tau*(k==Galaxy?.7f:.46f);
    p.yaw=.11f;p.spread=1;p.pitch=.084f;p.bank=-.1f;p.motion=.22f;
    return p;
}
struct Spline {
    static constexpr int ns=60;
    struct Basis {V root,X,Y,Z;};
    Basis knots[ns+1];
    Action a;
    Kind kind;
    float len;
    float sx,sy,scale,cx,cy;
    void pose(Action p,const Coat &skin,int w,int h,int mx,int my){
        a=p;kind=skin.kind;
        len=skin.extent;
        float point=.5f*len;
        V v{};

        for(int q=0;q<=ns;q++){
            float t=q/float(ns),tail=smooth(.14f,1.32f,t);
            float amp=(.07f+.64f*a.motion)*tail;
            float dip=a.pitch+.031f*tail*sin(a.time*2.45f-4*t);
            float sweep=a.yaw+amp*sin(a.beat-3.8f*t)+a.drift*smooth(.08f,1,t);
            float turn=a.bank-.097f*tail*cos(a.beat-4.8f*t);
            V x={cos(sweep)*cos(dip),sin(dip),sin(sweep)*cos(dip)};
            V z={-sin(sweep),0,cos(sweep)};
            V y=z.cross(x);
            if(q)v=v+(knots[q-1].X+x)*(.5f/ns);
            knots[q]={v,x,y*cos(turn)+z*sin(turn),z*cos(turn)-y*sin(turn)};
        }
        V center=bone(.46f).root;
        V shift=bone(.57f).X*(point-.46f);
        for(auto &b:knots)b.root=b.root-center-shift;
        scale=a.size/len;
        sx=w*mx*scale;sy=h*my*scale*16/9.f;
        cx=w*mx*a.centreX;cy=h*my*a.centreY;

    }
    Basis bone(float s) const {
        float t=sat(s)*ns;int n=std::min(int(t),ns-1);t-=n;
        auto x=knots[n],y=knots[n+1];
        return {mix(x.root,y.root,t),mix(x.X,y.X,t),mix(x.Y,y.Y,t),mix(x.Z,y.Z,t)};
    }
    V project(V p) const {
        const float rate=1/(1-.69f*p.z*scale);
        return {cx+sx*p.x*rate,cy+sy*p.y*rate,p.z};
    }
};


// Rendering is bounded by the silhouette, not by the width of the whole tank.
struct Screen {
    struct Vertex {V point;float u,v,light,spec;};
    struct Fragment {V c;float z;};
    static constexpr int mx=2,my=3,per=mx*my;
    int w,h,ox,oy,fw,fh;
    std::vector<Fragment> fragments;
    std::vector<Node> grid;
    std::vector<Vertex> model;
    Spline sk;
    Coat mat;
    double t;
    float beat,open,activity;
    uint8_t *bg=nullptr;
    const aquarium::RiverLight* sun=nullptr;
    const float *foreground=nullptr;
    float swimDepth=.24f;
    int l=0,r=0,top=0,bottom=0,nCells=0;
    explicit Screen(Kind kind,int width,int height):w(width),h(height),mat(kind){}
    Spline::Basis seam;
    static float softLimit(float x,float softness){
        return .5f*(x+std::sqrt(x*x+softness*softness));
    }
    void makeSeam(){
        seam=sk.bone(.997f);
        // A tangent frame carried by the end of the moving spine. Outside the
        // joint the free membranes can still twist and catch up with the flow.
        const float tilt=.19f*sk.a.drift+.093f*sin(beat-3.56f)*(.5f+activity);
        V x=seam.X;seam.X=x*cos(tilt)+seam.Z*sin(tilt);
        seam.Z=seam.Z*cos(tilt)-x*sin(tilt);
    }
    void begin(Action a,uint8_t *dst){
        bg=dst;sk.pose(a,mat,w,h,mx,my);
        t=a.time;beat=a.beat;open=a.spread;activity=a.motion;makeSeam();
        int x=std::max(0,int(w*(a.centreX-a.size*.72f))-3),y=std::max(0,int(h*(a.centreY-a.size*1.21f))-2);
        int e=std::min(w,int(w*(a.centreX+a.size*.72f))+4),f=std::min(h,int(h*(a.centreY+a.size*1.21f))+3);
        fw=(e-x)*mx;fh=(f-y)*my;ox=x*mx;oy=y*my;
        assert(fw>0&&fh>0);
        fragments.resize(fw*fh);
        for(auto &v:fragments)v.z=-4;
    }
    void finish(){
        l=w;r=-1;top=h;bottom=-1;nCells=0;
        for(int j=0;j<fh;j+=my){
            uint8_t *d=bg+4*((j+oy)/my*w+ox/mx);
            for(int i=0;i<fw;i+=mx,d+=4){
                V s{};int n=0;
                auto p=&fragments[j*fw+i];
                const float cover=foreground?foreground[((j+oy)/my)*w+(i+ox)/mx]:-4.f;
                for(int v=0;v<my;v++)for(int u=0;u<mx;u++) {
                    const auto& sample=p[v*fw+u];
                    if(sample.z<=-3.f || cover>swimDepth+.117f*sample.z)continue;
                    s=s+sample.c;n++;
                }
                if(!n)continue;
                const int X=(i+ox)/mx,Y=(j+oy)/my;
                l=std::min(l,X);r=std::max(r,X);top=std::min(top,Y);bottom=std::max(bottom,Y);nCells++;
                V c=(s+V{float(d[1]),float(d[2]),float(d[3])}*((per-n)/255.f))*(1.f/per);
                assert(std::isfinite(c.x+c.y+c.z));
                if(c.hi()>.855f){
                    float key=c.hi()-.855f;
                    c=c*((.855f+.145f*key/(key+.152f))/c.hi());
                }
                float y=c.mean(),chroma=c.hi();
                float grain=noise(X,Y);
                constexpr char ramp[]=".,:;~-=+i/|!s<vc7rxnotzX42a9k%N8W@#";
                const int idx=std::clamp(int((sizeof(ramp)-2)*(.072f+(.53f*y+.41f*chroma)+.095f*(grain-.5f))),0,int(sizeof(ramp))-2);
                d[0]=ramp[idx]-32;d[1]=u8(c.x);d[2]=u8(c.y);d[3]=u8(c.z);
            }
        }
    }
    inline void triangle(const Vertex& a,const Vertex& b,const Vertex& c,Part part,V tint){
        const auto A=a.point,B=b.point,C=c.point;
        int x0=std::max(0,int(std::ceil(std::min({A.x,B.x,C.x})-.5f)));
        int x1=std::min(fw-1,int(std::floor(std::max({A.x,B.x,C.x})-.5f)));
        int y0=std::max(0,int(std::ceil(std::min({A.y,B.y,C.y})-.5f)));
        int y1=std::min(fh-1,int(std::floor(std::max({A.y,B.y,C.y})-.5f)));
        if(x0>x1||y0>y1)return;
        float dx=B.x-A.x,dy=B.y-A.y, ex=C.x-A.x,ey=C.y-A.y;
        float det=dx*ey-dy*ex;
        if(std::abs(det)<.000008f)return;
        float inv=1/det;
        float bx=ey*inv,by=-ex*inv,cx=-dy*inv,cy=dx*inv;
        const Image &m=mat.sheets[part];
        for(int y=y0;y<=y1;y++){
            float ry=y+.5f-A.y,bw=bx*(x0+.5f-A.x)+by*ry,cw=cx*(x0+.5f-A.x)+cy*ry;
            auto dst=fragments.data()+y*fw+x0;
            for(int x=x0;x<=x1;x++,dst++,bw+=bx,cw+=cx){
                if(bw<-.00001f||cw<-.00001f||bw+cw>1.00001f)continue;
                float depth=A.z+bw*(B.z-A.z)+cw*(C.z-A.z);
                if(depth<=dst->z)continue;
                float uv=a.u+(b.u-a.u)*bw+(c.u-a.u)*cw;
                float r=a.v+(b.v-a.v)*bw+(c.v-a.v)*cw;
                Wet p=m.at(uv,r);
                if(p.opacity<.034f)continue;
                float f=a.light+bw*(b.light-a.light)+cw*(c.light-a.light);
                float s=a.spec+bw*(b.spec-a.spec)+cw*(c.spec-a.spec);
                V colour=p.rgb*f+(tint+p.rgb*.52f)*(p.shine*s);
                if(p.opacity<.99f){
                    V under;
                    if(dst->z>-3.9f)under=dst->c;
                    else{
                        auto q=bg+4*((y+oy)/my*w+(x+ox)/mx);
                        under=V{float(q[1]),float(q[2]),float(q[3])}*(1.f/255.f);
                    }
                    colour=mix(under,colour,p.opacity);
                }
                dst->c=colour;dst->z=depth;
            }
        }
    }
    template<class Fn>void surface(int nu,int nv,Part part,Fn fn){
        const int stride=nu+1;
        grid.resize((nu+1)*(nv+1));model.resize(grid.size());
        for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
            float u=i/float(nu),r=j/float(nv);
            grid[j*stride+i]=fn(u,r);
        }
#if defined(PHYSICAL_PROBE)
        record(part,grid,nu,nv);
        return;
#endif
        V light=V{float(-.34+.18*sin(.52*t)),-.69f,.78f}.unit();
        V halfv=(light+V{0,0,1}).unit();
        V tint=mat.kind==Moon||mat.native?V{.22f,.54f,.72f}:V{.66f,.60f,.52f};
        if(mat.kind==Galaxy)tint=V{.44f,.66f,.75f};
        for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
            int k=j*stride+i;
            V a=grid[k+(i<nu)].p-grid[k-(i>0)].p;
            V b=grid[k+(j<nv)*stride].p-grid[k-(j>0)*stride].p;
            V n=a.cross(b).unit();
            if(n.z<0)n=n*(-1);
            V pos=grid[k].p;
            auto p=sk.project(pos);
            float shine,lit;
            float deep=.96f+.115f*pos.z+.044f*sin(6*pos.x+t*1.13f+.98f*pos.y);
            if(part==Body){
                float along=grid[k].u;
                double vel=sk.a.centreX*8.9f+2.75f*along-.45f*t;
                float gloss=spike(n.dot(halfv)-1,.051f);
                float velvet=.51f+.48f*sat(n.dot(light))+.1f*std::abs(n.z);
                float lum=smooth(.32f,-.52f,2*grid[k].v-1.f);
                lit=deep*(velvet+.14f*lum);
                shine=(.105f+.61f*gloss+.183f*lum)*(.82f+.24f*sin(vel));
            }else{
                float fold=.49f+.39f*std::abs(n.dot(light))+.18f*std::abs(n.z);
                float glint=spike(n.dot(halfv)-1,.041f);
                float tip=grid[k].v;
                lit=deep*(fold+.087f*tip);
                shine=(.06f+.47f*glint+.14f*(1-std::abs(n.z)))*(.68f+.48f*tip);
                if(part==Arm)lit*=1.13f;
            }
            if(sun){
                float u=p.x/(mx*w),v=p.y/(my*h);
                float e=aquarium::RiverLight::scale(sun->shafts.at(u,v));
                lit*=1.09f+.21f*e;
                if(part==Body)shine*=1+.74f*e;
                else {shine*=1+.64f*e;lit+=.115f*e*grid[k].v;}
            }
            model[k]={{p.x-ox,p.y-oy,p.z},grid[k].u,grid[k].v,lit,shine};
        }
        for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){
            int k=j*stride+i;
            triangle(model[k],model[k+1],model[k+stride],part,tint);
            triangle(model[k+stride],model[k+1],model[k+stride+1],part,tint);
        }
    }
    // Two elliptical cross sections meet in a tapered snout and tailstock.
    void body(){
        for(int side:{-1,1}){
            surface(52,19,Body,[&](float u,float r){
                float phase=(r-.5f)*pi;
                float v=sin(phase);
                auto b=sk.bone(u);
                float z=mat.thickness(u)*cos(phase);
                float gill=-.006f*spike(u-.296f,.012f)+.006f*spike(u-.26f,.034f)*(1+.45f*sin(t*6));
                V p=b.root+b.Y*mat.height(u,v)+b.Z*((z+gill*sq(cos(phase)))*side);
                return Node{p,u,.5f+.5f*v};
            });
        }
#if !defined(PHYSICAL_PROBE)
        for(int dir:{-1,1})eye(dir);
#endif
    }
    void eye(float side){
        float u=.122f,r=mat.native?.038f:.041f;
        const auto b=sk.bone(u);
        V center=b.root-b.Y*.028f+b.Z*(side*mat.thickness(u)*.97f);
        if(b.Z.z*side<-.42f)return;
        float gaze=std::clamp(side*b.Z.z,-1.f,1.f);
        V q=sk.project(center);
        float radius=sk.sx*r*1.04f;
        float ratio=sk.sy/sk.sx;
        float sx=std::max(.42f,.92f*std::abs(gaze)+.08f);
        int x0=std::max(0,int(q.x-ox-radius*1.2f)-1),x1=std::min(fw-1,int(q.x-ox+radius*1.2f)+1);
        int y0=std::max(0,int(q.y-oy-radius*ratio*1.3f)-1),y1=std::min(fh-1,int(q.y-oy+radius*ratio*1.3f)+1);
        for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
            float x=(i+ox+.5f-q.x)/(radius*sx),y=(j+oy+.5f-q.y)/(radius*ratio);
            float d=sqrt(x*x+y*y);if(d>1.16f)continue;
            float f=q.z+.50f*r*sqrt(sat(1.f-.68f*d*d));
            auto &pix=fragments[j*fw+i];
            if(f<pix.z-.003f)continue;
            V colour=rgb(0x050912);
            V iris=mat.kind==Dumbo?rgb(0x98aded):mat.kind==Moon?rgb(0x31adae):rgb(0xe5b052);
            colour=mix(colour,iris*(.65f+.51f*y),smooth(.57f,.71f,d)*smooth(1.07f,.91f,d));
            colour=colour+rgb(0xfeeedc)*(.29f*spike(d-.79f,.061f));
            colour=colour+rgb(0xdceffe)*(.3f*spike(d-.49f,.2f)*smooth(.1f,-.36f,y));
            float blink=smooth(.349f,.163f,sqrt(sq(x+.24f)+sq(y+.32f)));
            colour=mix(colour,V{1.3f,1.37f,1.49f},blink);
            pix={colour,f};
        }
    }


    float edge(float u,double a,float freq,float b)const{
        float asym=sin(tau*freq*u+.29f*sin(13*u)+b+a);
        float rag=.76f*sin(45.6f*u+1.3f*a+b)+.44f*sin(74*u+b-a)+.31f*cos(128.6f*u+b+.7f*a);
        return asym+.49f*rag;
    }
    void fan(){
        int num=mat.kind==Crown?190:mat.frill?124:mat.native?70:94;
        const auto &base=seam;
        const float curl=beat-3.64f;
        const float draw=1-open;
        surface(num,17,Caudal,[&](float u,float r){
            float turn=(2*u-1);
            float sag=.052f*sin(beat*.64f-.95f*r)+.035f*draw;
            float angle=turn*(.89f+.62f*open)+sag+.045f*sin(5*u-1.6f*r+.44f*t);
            float sweep=(1-.13f*sq(turn))*(mat.extent-.997f);
            float fleck=edge(u,.64f*t,mat.frill?9:6,2.16f);
            double fold=tau*(mat.frill?10.5f:7.12f)*u+.89f*sin(13*u+2*r)+2.85f*r-1.4f*t;
            float wave=sin(fold)+.4f*sin(1.93f*fold+1.47f);
            float real=.55f*sin(20*u+1.15f*t-r)+.39f*cos(35.2f*u-1.23f*t+3*r);
            float length=sweep*(1+(mat.frill?.046f:.024f)*fleck+.027f*real);
            float x=.008f+length*cos(angle);
            float y=length*sin(angle)*1.04f;
            if(mat.frill){float layers=std::abs(sin(16.7f*u+.63f*sin(12*u)+.23f*t));x+=.048f*layers*cos(angle);y+=.045f*layers*sin(angle);x+=.013f*wave;}
            if(mat.kind==Fork){
                float b=std::abs(turn);
                x=.30f+.29f*pow(b,2.86f)+.032f*sq(b)*sin(9*t*.14f+turn*8)+.009f*fleck;
                y=turn*(.143f+.111f*open)+.021f*flect(u,t)+.068f*sin(t*1.13f+4*u)*sq(b)+.048f;
            }else if(mat.kind==Round){
                x=.085f+.329f*cos(turn*1.45f)+.009f*fleck;
                y=.212f*sin(turn*1.37f)*(.69f+.31f*open);
            }else if(mat.kind==Galaxy){
                x=.015f+.334f*cos(angle)+.007f*fleck;
                y=.348f*sin(angle)+.01f*fleck;
            }else if(mat.kind==Dumbo){
                x*=1.08f;y*=1.06f;
            }
            if(mat.kind==Crown){
                float b=.5f-.5f*cos(tau*19.f*u);
                float rate=.644f+.336f*b*b*b+.035f*sin(31.7f*u-1.3f*t);
                x*=rate;y*=rate;
            }
            float zc=(.067f+.14f*activity)*r*r*sin(curl-1.64f*r+1.15f*turn)+sk.a.drift*.08f*r*r;
            float dz=(mat.frill?.084f:.047f)*r*(.48f+.52f*r)*wave+.06f*r*real+zc;
            float loose=mat.native||mat.kind==Galaxy?.57f:1;
            // A ray twists slightly as the outer membrane catches up.
            float lag=.056f*r*(1-r)*sin(8*u-1.1f*t+2*r);
            float xx=r*(x-.019f*sq(wave)*loose*sq(r))+.069f*r*(1-r)+lag;
            float yy=mix(mat.height(1.f,turn)*.985f,y,r)+.033f*r*(1-r)*wave+.033f*r*r*loose*sin(9*u-3.45f*r+1.55f*t);
            // The broad fan starts at the actual last cross-section. Only
            // the margin near the neighbouring membranes needs a contact plane.
            xx=.056f*r+softLimit(xx-.056f*r,.017f*r);
            float free=dz*loose;
            float gap=.002f+.005f*r;
            float plane=gap+softLimit(free-gap,.008f+.017f*r);
            float coat=smooth(.09f,.54f,std::abs(turn));
            float depth=mix(free+.003f,plane,coat);
            V p=base.root+base.X*xx+base.Y*yy+base.Z*depth;
            return Node{p,u,r};
        });
    }
    static float flect(float u,double t){return sin(6*u+t*1.66f);}
    void mantle(bool up){
        auto kind=mat.kind;
        const float s0=mat.native?(up?.292f:.277f):(up?.496f:.276f);
        const float s1=mat.compact?(up?.95f:.962f):.99f;
        const float sign=up?-1.f:1.f;
        surface(mat.kind==Crown?(up?100:150):mat.frill?92:71,13,up?Dorsal:Anal,[&](float u,float r){
            float s=mix(s0,s1,u);
            auto b=sk.bone(s);
            float h=mat.height(s,sign)*.985f;
            float x,y;
            if(mat.native){
                float peak=mat.kind==Round?.201f:.192f;
                x=s+.051f+.024f*sin(u*pi)+.168f*std::pow(u,3.6f)+.199f*std::pow(u,16.f);
                y=(.146f+peak*smooth(-.05f,.28f,u))*(.79f-.299f*u);
                y+=.124f*std::pow(u,7.f)+.018f*sq(u);
                if(!up)y+=.031f*sin(u*pi);
                y*=.80f+.20f*open;
            }else if(kind==Galaxy){
                if(up){
                    x=curve(u,{.437f,.55f,.66f,.79f,.95f,1.045f,1.14f});
                    y=curve(u,{.16f,.279f,.352f,.361f,.322f,.291f,.236f});
                }else{
                    x=curve(u,{.309f,.406f,.56f,.76f,.925f,1.024f,1.103f});
                    y=curve(u,{.178f,.227f,.252f,.299f,.38f,.365f,.21f});
                }
            }else if(up){
                x=curve(u,{.55f,.58f,.675f,.798f,.914f,1.062f,1.202f,1.304f,1.333f});
                y=curve(u,{.167f,.334f,.461f,.551f,.61f,.62f,.563f,.473f,.365f});
            }else{
                x=curve(u,{.353f,.425f,.482f,.555f,.702f,.861f,1.013f,1.13f,1.218f,1.22f});
                y=curve(u,{.206f,.349f,.489f,.557f,.642f,.687f,.69f,.643f,.534f,.356f});
            }
            float shift=(up?1.35f:3.02f);
            float wide=kind==Rose?1.13f:kind==Dumbo?.728f:1.f;
            float w=smooth(-.10f,.29f,u);
            y=mix(std::abs(h),y,wide*(.60f+.4f*open))+.041f*w*(1-open);
            x+=.18f*(1-open)*w*(mat.compact?.48f:1.f);
            if(kind==Dumbo)x=mix(s,x,.81f);
            if(kind==Crown){
                float b=.5f-.5f*cos(tau*(up?10:15)*u);
                float rate=.68f+.32f*b*b*b;
                x=mix(s,x,rate);y=mix(std::abs(h),y,rate);
            }
            if(mat.native||kind==Galaxy)wide*=.50f;
            float a=r*r*w*wide;
            double phase=(up?9:12)*u*tau+3.1f*r+sin(11.6f*u-1.9f*r)+shift-1.58f*t;
            float wave=sin(phase)+.33f*sin(1.86f*phase);
            double t1=t*(up?1.03f:1.17f);
            float trim=edge(u,t1,mat.frill?9.f:4.8f,shift);
            float power=(mat.frill?.031f:.017f)*trim;
            float dx=r*(x-s)+a*(.022f*sin(t1-r*4.61f+u*9)+power*cos(6*u))
                     +wide*r*(1-r)*(.12f*cos(11*u+1.51f*r+t1)-.09f);
            // The trailing rays on a long veil curve along the peduncle.
            // They overlap the fan in projection, on opposite sides of the seam.
            if(!mat.compact)dx+=.196f*r*(1-r)*smooth(.75f,.991f,u);
            float dy=mix(h,y*sign,r)+a*(power*sign+.018f*sin(14*u-1.7f*r+t1)+.009f*wave);
            float dz=wide*r*(.035f*wave+.06f*r*sin(13*u-3*r+shift+t1*1.41f))+
                     (.04f+.12f*activity)*r*u*sin(beat-2.8f*u-1.52f*r);
            if(mat.frill)dz+=.049f*a*cos(7*u*tau-2.24f*r+t1);
            if(mat.native&&u>.78f)dz+=.029f*sq(r)*sin(t1+u*8)*w;
            // Keep the root sunk into the skin by a fraction of a cell, then
            // let the leading ray clear the shoulder as the shape changes.
            float safe=sign*mat.height(s+dx,sign)+.013f*smooth(.0f,.30f,r)-.0025f;
            dy=sign*(safe+softLimit(sign*dy-safe,.016f*r));
            V p=b.root+b.X*dx+b.Y*dy+b.Z*(dz-.012f*r+.004f*r*sign);
            V d=p-seam.root;
            float near=smooth(-.162f,-.039f,d.dot(seam.X));
            float gap=.002f+.005f*r;
            if(near>0)p=p-seam.Z*(near*softLimit(d.dot(seam.Z)+gap,.011f+.018f*r));
            return Node{p,u,r};
        });
    }
    void ribbon(float dir){
        const bool nat=mat.native;
        float x0=nat?.216f:.252f;
        auto b=sk.bone(x0);
        float shift=.6f*dir;
        float k=.55f*sin(2.8f*t+shift);
        float sweep=nat?.27f:mat.kind==Galaxy?.32f:.387f;
        surface(7,21,Stream,[&](float u,float r){
            float tip=.066f+.934f*std::pow(std::max(0.f,sin(pi*r)),.61f);
            float width=(nat?.0145f:.046f)*tip*(2*u-1);
            float lean=.028f+.121f*r+.054f*dir+.071f*sin(2*t+dir-4.6f*r);
            if(nat)lean=.104f+.093f*dir+.034f*sin(t*2.55f-3*r+dir);
            float dx=lean*r+.018f*dir+width;
            float dy=.11f+r*sweep*(.91f+.11f*dir+.06f*k)-width*.45f;
            float dz=dir*(.043f+.16f*r)+.037f*r*sin(.97f+3.29f*t-3.7f*r);
            V p=b.root+b.X*dx+b.Y*dy+b.Z*dz;
            return Node{p,u,r};
        });
    }
    void ear(float dir){
        const bool big=mat.kind==Dumbo;

        double ph=tau*(big?1.51f:2.49f)*t+dir*.49f+.27f*sin(2.6f*t);
        auto b=sk.bone(.305f);
        float w=big?.373f:.165f;
        surface(big?52:24,big?11:7,Arm,[&](float u,float r){
            double phase=ph-.71f*r+.19f*cos(5*u);
            float push=(big?.71f:.58f)+.49f*sin(phase);
            float angle=(u-.5f)*(big?2.28f:1.58f)+.31f+.23f*cos(phase);
            float length=w*(1.f+.042f*edge(u,phase*.4f,5.3f,.41f))*(.99f-.81f*sq(u-.5f));
            float width=r*length;
            float flutter=.020f*r*r*sin(49*u+4.5f*r-ph);
            float dx=width*cos(angle)*cos(push)+flutter;
            float dy=.01f+.018f*(u-.5f)+width*sin(angle)+.042f*r+.009f*r*sin(5*u-phase);
            float dz=dir*(.091f+.010f*r+.012f*sin(6*u+phase)*r+width*(.27f+.68f*sin(push))+flutter);
            float safe=mat.thickness(.305f+dx)+.008f*smooth(0,.25f,r)-.0015f;
            if(big){
                // The broad pectoral can sweep far down the turning flank. Use
                // the bent trunk section at its reach, not just the shoulder.
                const auto under=sk.bone(.305f+dx);
                const float bend=dir*((under.root-b.root).dot(b.Z));
                const float roll=std::abs(under.Y.dot(b.Z))*.166f;
                safe+=smooth(.03f,.27f,r)*(.011f+softLimit(bend,.008f)+roll+.14f*dx*dx);
            }
            dz=dir*(safe+softLimit(dir*dz-safe,.01f*r));
            V p=b.root+b.X*dx+b.Y*dy+b.Z*dz;
            return Node{p,u,r};
        });

    }
    void paint(Action a,uint8_t* field){
        begin(a,field);
        float which=sk.bone(.33f).Z.z>0?1.f:-1.f;
        ear(-which);ribbon(-which);
        mantle(true);mantle(false);fan();body();
        ribbon(which);ear(which);
        finish();
    }
};
} // namespace fin
