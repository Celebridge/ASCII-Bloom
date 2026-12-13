#include "Ninth.hpp"
#include <cassert>
#include <cstdio>
using namespace ninth;
float len2(Point d){return hypotf(d.x,d.y*1.6f);}
Point diff(Point a,Point b){return {a.x-b.x,a.y-b.y};}
int main(){
  float maxRot=0,maxSpeed=0,lo=575,hi=0,top=202,ang=0,worst=0;double fastest=0,sharp=0;int n=0;
  for(int i=1;i<int(duration*60)-1;i++){
    double now=i/60.;auto p=sample(now);auto a=pose(p); auto prev=pose(sample(now-1./60.)),next=pose(sample(now+1./60.));
    auto v=diff(next.spot,prev.spot);float speed=len2(v)*30;
    if(speed>maxSpeed){maxSpeed=speed;fastest=now;}
    if(now>unlockAt && now<landing){
        lo=std::min(lo,a.spot.x);hi=std::max(hi,a.spot.x);top=std::min(top,a.spot.y);
        ang+=remainder(atan2((a.spot.y-72)*1.6,a.spot.x-278)-atan2((prev.spot.y-72)*1.6,prev.spot.x-278),2*M_PI);
    }
    if(a.flight>.1&&a.rest<.01&&speed>2.){
        float rot=fabsf(remainderf(next.yaw-a.yaw,2*M_PI))*60; if(rot>maxRot){maxRot=rot;sharp=now;}
        float gap=fabsf(remainderf(a.yaw-atan2f(v.x,-v.y*1.6f),2*M_PI));
        worst=std::max(worst,gap);n++;
    }
  }
  printf("heading %d worst %.2f degrees; speed %.2f at %.2f, peak turn %.2f at %.2f | x%.1f..%.1f, top %.1f total %.2f turns\n",n,worst*180/M_PI,maxSpeed,fastest,maxRot,sharp,lo,hi,top,ang/(2*M_PI));
  assert(n>1750&&worst<.03f&&maxSpeed<100&&maxRot<8);
  assert(lo<80&&hi>495&&top>8&&top<24&&ang>2*M_PI);
  const auto a=pose(sample(0)),b=pose(sample(31)),c=pose(sample(43));
  assert(a.light==0&&a.flight==0&&c.light==0&&c.flight==0&&b.light==1&&b.rest==1);
  assert(b.spot.x>160 && b.spot.x<168 && b.spot.y<16);
  for(int i=0;i<70;++i){
    Passage q;
    q.present(Stage::Locked,1);
    double t=1.02+i*.105;
    Phase old=q.frame(t);
    q.present(Stage::Desktop,t);
    assert(len2(diff(q.frame(t).center,old.center))<.001);
    float right=0;
    for(int j=0;j<16*34;j++){
      auto v=q.frame(t+j/16.);
      right=std::max(right,v.center.x);
      assert(v.center.y>5 && v.center.y<188 && v.center.x>30 && v.center.x<550);
    }
    assert(right>490&&q.frame(t+34).trip==1);
  }
  Passage e;
  e.present(Stage::Locked,0);e.present(Stage::Desktop,10);
  float err=0;
  for(int i=0;i<82;i++){
    double now=10.2+i*.19;auto a=e.frame(now);
    e.present(i%2?Stage::Desktop:Stage::Locked,now);auto b=e.frame(now);
    err=std::max(err,len2(diff(pose(b).spot,pose(a).spot)));
  }
  assert(err<.001);
  printf("worst interruption jump: %.4f\n",err);
}
