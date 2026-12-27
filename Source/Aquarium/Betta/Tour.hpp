#pragma once
#include "Betta.hpp"
namespace fin {
inline Action tour(double sec,Kind k,float nominal=0.203f,double offset=0){
    bool quiet=k==Rose||k==Dumbo||k==Silk;
    const bool plakat=k==Galaxy,nat=k==Round||k==Fork;
    float speed=quiet?.91f:plakat?1.23f:nat?1.08f:1;
    // Preserve sub-frame increments on a machine that has been up for days.
    const double t=sec*speed+offset;
    const double a=std::remainder(t,40.)*(6.283185307179586/40.)+.668;
    // One stroke, glide, hover and a smaller correction; forward distance never runs backwards.
    float b=a+.174f*sin(4*a-.37f)+.041f*sin(6*a+.13f);
    float db=1+.696f*cos(4*a-.37f)+.246f*cos(6*a+.13f);
    float near=sin(b),scalar=cos(b),narrow=.31f;
    float yaw=std::atan2(-narrow*scalar,near);
    float turn=narrow/(near*near+sq(narrow*scalar));
    float bend=std::min(1.58f,.36f*turn*(.85f+.30f*db));
    float drive=sat(.49f*db+.08f*turn);
    float lift=sin(3*b+.71f),v2=cos(2*b-.76f);
    float pulse=sin(7*a+.58f);
    float rise=sin(5*a+1.54f);
    float flaring=smooth(.25f,.89f,std::abs(near))*smooth(.395f,1.16f,1.35f-.59f*db+.16f*rise);
    Action p;
    p.time=t;
    p.centreX=.504f+(.166f+.024f*near)*scalar+.003f*sin(5*a+.2f);
    p.centreY=.446f+.064f*lift+.024f*v2+.011f*rise+.0024f*sin(12.f*a);
    p.size=nominal*(.913f+.118f*near+.029f*sin(4*a+.37f));
    p.pitch=-.151f*cos(3*b+.71f)+.034f*sin(2*b-.76f)+.047f*sin(7*a+1.23f)+.030f*pulse;
    p.yaw=yaw+.292f*bend+.046f*sin(7*a-.89f)+.041f*sin(3*a);
    p.bank=.103f*sin(6*a+1.4f)-.048f*cos(3*b)+.094f*bend;
    p.spread=.42f+.103f*cos(5*a-.43f)+.512f*flaring-.123f*bend;
    if(nat)p.spread=.46f+.46f*flaring+.11f*cos(6*a);
    p.spread=std::clamp(p.spread,.115f,1.f);
    p.motion=(quiet?.85f:1.f)*(.076f+.43f*drive+.045f*cos(8*a));
    // The tail edge carries an additional 16/25 harmonic.
    const double longBeat=std::remainder(t,1000.)*(6.283185307179586/40.)+.668;
    p.beat=longBeat*(plakat?32:nat?27:quiet?19:22)+1.61*sin(4*a-.37)+.27*sin(6*a+.66);
    p.drift=-bend;
    return p;
}
}
