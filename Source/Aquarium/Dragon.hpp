#pragma once
#include "Aquatic.hpp"

// A solitary surface cruiser. Everything from barbels to fin rays is
// attached to a curved spine before projection onto the fixed type grid.
namespace aquarium {
template<int W> struct Dragon {
    static constexpr int H=rowsFor(W), N=W*H, wx=W*MX, hy=H*MY, sub=wx*hy;
  struct Vec {
    double x,y,z;
    Vec operator+(const Vec& b)const{return{x+b.x,y+b.y,z+b.z};}
    Vec operator-(const Vec& b)const{return{x-b.x,y-b.y,z-b.z};}
    Vec operator*(double s)const{return{x*s,y*s,z*s};}
  };
  static inline Vec lerp(Vec a, Vec b, double s){return a+(b-a)*s;}
  static inline double fractD(double x){return x-floor(x);}
  static inline double band(double x,double a,double w){return fade(w,.0,abs(x-a));}
  static inline double arcLight(double x,double w){double a=clip(1.-sq(x/w));return a*a;}
  static constexpr int red=0,gold=1,silver=2;
  struct State {
    double time=0,travel=.304,beat=-.28,excite=0,pitch=0,aim=0,lean=0;
  } m;
  int kind=red;
  // Centre line of a lap. Distance is measured along the curve, so
  // reversing direction never requires a flip or an x-scale transition.
  static constexpr double half=1.553,straight=.55,bend=half-straight,lap=2*half;
  static constexpr int steps=2048,bones=144;
  static constexpr double camera=3.15;
  Vec path[steps+1];
  struct BodyFrame {Vec at,up,side;double yaw,pitch,roll;};
  BodyFrame spine[bones+1];
  struct Loft {double a,b,r;};
  Loft hull[bones+1];
  double length=1;
  double yawAt(double distance)const{
    double d=distance+.5*straight;
    double lapNo=floor(d/half);
    double f=clip((d-lapNo*half-straight)/bend);
    return -pi*(lapNo+f-.44*sin(tau*f)/tau);
  }
  Vec where(double distance)const{
    double s=fractD(distance/lap)*steps;
    int n=int(s);if(n>=steps)return path[0];
    return lerp(path[n],path[n+1],s-n);
  }
  void initialize(){
    Vec pos{0,0,0};
    for(int j=0;j<=steps;j++){
      path[j]=pos;
      double a=yawAt((j+.5)*lap/steps);
      pos=pos+Vec{cos(a),0,sin(a)}*(lap/steps);
    }
    Vec origin=(path[0]+path[steps/2])*.5;
    for(auto&v:path)v=v-origin;
    path[steps]=path[0];
    select(kind);
  }
  void select(int id){
    if(id<red||id>silver)return;
    kind=id;length=kind==silver?1.016:kind==gold?.947:.963;
    prepareHull();
  }
  BodyFrame frame(double s)const{
    const double z=clip(s)*bones;
    int a=int(z);
    if(a>=bones)return spine[bones];
    double f=z-a;
    const auto &A=spine[a],&B=spine[a+1];
    return {lerp(A.at,B.at,f),lerp(A.up,B.up,f),lerp(A.side,B.side,f),mix(A.yaw,B.yaw,f),mix(A.pitch,B.pitch,f),mix(A.roll,B.roll,f)};
  }
  void pose(){
    const double t=m.time,th=m.travel;
    const double heave=.058*sin(.233*t+.31)+.045*sin(.429*t-.65)+.033*sin(.096*t+.24);
    const double trim=.018+.067*cos(.233*t+.31)+.061*cos(.429*t-.65)-.032*cos(.35*t)+m.pitch;
    const double baseRoll=.071*sin(t*.767-.6)+.034*sin(t*1.11)+m.lean;
    const double sway=.62+.26*sin(t*.74+1.23)+.17*sin(t*1.66)+.42*m.excite;
    constexpr int pivot=20;
    Vec pos{0,0,0},previous{0,0,0};
    for(int j=0;j<=bones;j++){
      const double s=double(j)/bones;
      const double rigid=fade(.096,.28,s);
      const double offset=(s-double(pivot)/bones)*length*rigid;
      const double following=yawAt(th-offset*.94);
      const double lag=(kind==silver?6.01:5.57)*s;
      double beat=(.021+.624*s*s*s+.059*fade(.66,.84,s))*sway*sin(m.beat-lag)+.034*sin(1.26*m.beat+1.8-3*s)*s;
      double yaw=following+beat;
      double tilt=trim*(1-.57*s)+.022*sin(t*.92-4*s)-.068*(s-.31)+.053*sin(m.beat*.54-4*s)*s*s;
      double roll=baseRoll+.048*sin(m.beat-3*s+.81);
      double c=cos(yaw),b=sin(yaw),u=sin(tilt),v=cos(tilt),w=sin(roll),q=cos(roll);
      Vec forward={c*v,u,b*v},side={-b,0,c},up={-c*u,v,-b*u};
      if(j)pos=pos-(forward+previous)*(.5*length/bones);
      previous=forward;
      spine[j]={pos,up*q-side*w,side*q+up*w,yaw,tilt,roll};
    }
    const Vec root=where(th)+Vec{0,.023+heave+m.aim+.034*sin(th*1.45+.72),0};
    Vec shift=root-spine[pivot].at;
    for(auto&f:spine)f.at=f.at+shift;
  }
  Vec at(double s,double h,double r)const{
    BodyFrame f=frame(s);
    return f.at+(f.up*h+f.side*r)*length;
  }
  struct Node {double x,y,z,u,v;};
  struct Fragment {float z,u,v;int material;};
  Fragment frag[sub];
  uint8_t occupied[N];
  uint8_t cells[4*N];
  int xmin=0,xmax=0,ymin=0,ymax=0;
  int present=0;
  Node project(Vec P,double u=0,double v=0,double bias=0)const{
    double scale=camera/(camera-P.z);
    return {(.5+P.x*scale/ar)*wx-.5,(.50-P.y*scale)*hy-.5,P.z+bias,u,v};
  }
  void triangle(Node a,Node b,Node c,int material){
    int lx=int(max(0,ceil(min(a.x,b.x,c.x)))),hx=int(min(wx-1,floor(max(a.x,b.x,c.x))));
    int ly=int(max(0,ceil(min(a.y,b.y,c.y)))),hy1=int(min(hy-1,floor(max(a.y,b.y,c.y))));
    if(lx>hx||ly>hy1)return;
    double dx=b.x-a.x,dy=b.y-a.y,ex=c.x-a.x,ey=c.y-a.y;
    double d=dx*ey-dy*ex;
    if(abs(d)<.00001)return;
    double ux=ey/d,uy=-ex/d,vx=-dy/d,vy=dx/d;
    double bu=b.u-a.u,bv=b.v-a.v,bz=b.z-a.z;
    double cu=c.u-a.u,cv=c.v-a.v,cz=c.z-a.z;
    for(int y=ly;y<=hy1;y++){
      int k=y*wx+lx,cell=(y/MY)*W;
      double u=(lx-a.x)*ux+(y-a.y)*uy,v=(lx-a.x)*vx+(y-a.y)*vy;
      for(int x=lx;x<=hx;x++,k++,u+=ux,v+=vx){
        if(u<-.0001||v<-.0001||u+v>1.0001)continue;
        int idx=cell+x/MX;
        if(!occupied[idx]){
          occupied[idx]=1;
          int origin=(y/MY)*MY*wx+(x/MX)*MX;
          for(int i=0;i<MY;i++)for(int j=0;j<MX;j++)frag[origin+wx*i+j].z=-8;
        }
        const double z=a.z+bz*u+cz*v;
        if(z<=frag[k].z)continue;
        frag[k]={float(z),float(a.u+bu*u+cu*v),float(a.v+bv*u+cv*v),material};
      }
    }
  }
  void panel(const Node&a,const Node&b,const Node&c,const Node&d,int material){
    triangle(a,b,c,material);triangle(c,d,a,material);
  }
  #include "ArowanaLoft.inc"
  #include "ArowanaInk.inc"
};
}
