#pragma once
#include "Library.hpp"
#include "Passage.hpp"

namespace aquarium {
// Home coordinates are in the drawing, measured from its upper left.
// Each stable (species, ordinal) pair has a lane. Turning, roll and body
// flex come from a path in x/y/depth, not a left/right sprite switch.
struct Exhibit {
    struct Point {
        double x=0,y=0,z=0;
        Point operator+(Point p)const{return {x+p.x,y+p.y,z+p.z};}
        Point operator-(Point p)const{return {x-p.x,y-p.y,z-p.z};}
        Point operator*(double scale)const{return {x*scale,y*scale,z*scale};}
        Point& operator+=(Point p){return *this=*this+p;}
        double dot(Point p)const{return x*p.x+y*p.y+z*p.z;}
        double length()const{return sqrt(dot(*this));}
        Point unit()const{return *this*(1/max(.000001,length()));}
    };
    static double seed(int tag,int n){
        return grainAt(13073u+tag*8291u+n*73u);
    }
    static double pulse(double x){return sq(clip(.5+.5*sin(x)));}
    static Point shelter(int id,int animal,int n){
        if(id==7){
            switch(animal){
                case 19:return {.837,.752,.202};
                case 24:return {.537,.772,.077};
                case 25:return {.293,.832,.19};
                case 23:return {.228,.608,.15};
                case 21:return {.742,.604,.26};
                default:return {.522,.832,.31};
            }
        }
        if(id==8){
            switch(animal){
                case 19:return {.891,.640,.2};
                case 24:return {.255,.693,.091};
                case 25:return {.259,.654,.19};
                case 21:return {.294,.512,.21};
                default:return {.562,.804,.29};
            }
        }
        if(id==20 && animal==21)return {n==0?.231:.316,.578,.254};
        if(id==21){
            switch(animal){
                case 19:return {.207,.649,.277};
                case 24:return {.763,.632,.281};
                case 25:return {.676,.726,.191};
                case 21:return {.394,.606,.244};
                default:return {.55,.63,.19};
            }
        }
        if(id==9)return animal==23?Point{.216,.592,.21}:Point{.765,.71,.23};
        if(id==6)return {.393,.443,.17};
        return {(n%2?.66:.33),.48,.18};
    }
    static Point path(int id,int type,int n,double t){
        const auto &s=species(type);
        const auto &env=habitat(id);
        const int tag=type*79+n;
        const double u=seed(tag,0),v=seed(tag,1),w=seed(tag,2),bias=tau*seed(tag,3);
        // Distribute successive members across the width, height and depth of
        // the group independently so a small school already has several rows.
        const double depth=2*fractD(.31+.618033989*n+.43*seed(type,14))-1.;
        const double sense=(type%3==0?-1.:1.);
        const double speed=s.speed*(.92+.16*seed(tag,4));
        double x=env.x,y=env.y,z=0.;
        // Faster tail strokes on the first part of a cycle followed by a
        // longer coast. Keep the phase always advancing around the bend.
        const bool dart=s.action==Action::Dart;
        const double kicks=(dart?.22:.077)*(sin(2.20*t+bias)+.22*sin(4.40*t+2*bias));
        double phase=sense*speed*1.98*(t+kicks)+bias;
        switch(s.action){
            case Action::School:{
                const double group=.759*type+.182*id;
                const double sweep=sense*s.speed*2.74*(t+.34*sin(.844*t+group));
                const double arc=group+sweep+.83*(u-.5)+.21*depth+.12*sin(.64*t+bias)+s.speed*kicks;
                double lane=env.y+(s.zone==Zone::Upper?-.117:.008);
                if(type==10)lane=env.y+.035;
                if(type==22)lane=.35;
                const double spreadX=type==10?.33:.254;
                const double slot=fractD(.19+.618033989*n+.29*seed(type,11));
                const double row=fractD(.09+.754877666*n+.38*seed(type,12));
                x=env.x+(id==6?.185:.242)*sin(arc)+(slot-.5)*spreadX+.015*sin(.74*t+bias);
                z=.006+(.322+.068*v)*cos(arc)+.121*depth+.071*sin(.32*t+bias);
                y=lane+.082*sin(arc*.76+.29*type)+.047*sin(.39*t+.71*type)+
                    (row-.5)*(type==10?.303:.218)+.018*cos(.68*t+bias)+.143*z;
                break;
            }
            case Action::Dart:
                if(type==25){
                    auto p=shelter(id,type,n);
                    double peep=pulse(t*.74+bias);
                    const double q=.72*t+bias;
                    x=p.x+.038*sin(q)+.034*peep+.055*n;
                    y=p.y-.098-.093*peep+.014*sin(1.55*q);
                    z=p.z+.067*cos(q);
                }else{
                    phase=sense*s.speed*2.24*(t+kicks)+.373*type+(u-.5)*1.62+.08*sin(.59*t+bias);
                    x=env.x+.288*sin(phase)+(v-.5)*.196;
                    z=.282*cos(phase)+.23*(u-.45)+.059*sin(.40*t+bias);
                    y=.236+.079*sin(phase*1.36)+.160*(w-.5)+.027*cos(t*1.29+bias)+.098*z;
                }
                break;
            case Action::Display:
                if(type==6){
                    const int pair=n/2;
                    double a=(n%2?1.:-1.);
                    const double q=.42*(t+.21*sin(.85*t+pair))+1.88*pair+.54*id;
                    x=.50+a*(.069-.234*sin(q))+.037*sin(q*.54+pair);
                    z=.013+.296*cos(q)+.092*a+.077*sin(.39*t+pair);
                    y=.178+.087*(pair%3)+.032*a+.018*cos(1.04*t+.4*n)+.103*z;
                }else{
                    const double q=.82*t+bias;
                    x=.497+.153*sin(q)+.022*cos(1.25*t)+.14*(n-.5);
                    y=.451+.073*cos(q)+.024*sin(1.85*t+bias);
                    z=.059+.250*cos(q)+.045*sin(.37*t+bias);
                }
                break;
            case Action::Bottom:{
                double lo=.105,hi=.892;
                if(id==2){lo=.352;hi=.646;}
                if(id==5){lo=.334;hi=.681;}
                if(id==6){lo=.28;hi=.704;}
                if(id==1){lo=.27;hi=.618;}
                phase=t*(.39+.13*u)+.134*sin(t*1.30+bias)+bias;
                // The first few cories work adjacent patches. Later
                // arrivals share those patches on different depth planes.
                const int patch=(n+(type==8?1:0))%3;
                const double reach=std::min(.112,(hi-lo)*.151);
                const bool mixedBed=type==8 && hi-lo>.55;
                const double slot=(mixedBed?.285+.399*(n%2):.086+.399*patch)+.089*(v-.5);
                x=lo+reach+(hi-lo-2*reach)*slot+reach*sin(phase);
                const double hop=pulse(1.1*t+1.19*n+type);
                const double near=fractD(.68+.381966011*n+(type==8?.54:0.));
                y=.845+.075*near+.009*w+.011*cos(phase)+.004*cos(phase*2.14)-.014*hop;
                z=.489+.051*near+.039*cos(phase);
                break;
            }
            case Action::Graze:
                if(type==26){
                    auto p=shelter(id,type,n);
                    double q=phase*2.45+.069*sin(t*2.18+bias);
                    x=p.x+.157*sin(q)+n*.067;
                    y=.811+.036*cos(q)-.036*pulse(4.57*t+bias);
                    z=.45+.044*cos(q);
                }else{
                    auto p=shelter(id,type,n);
                    double q=.334*t+bias;
                    x=p.x+(id==7?-.123:.122)+.159*sin(q)+.004*cos(t*3.82);
                    y=(id==20?.501:.552)+.123*cos(1.46*q)+.022*pulse(3.28*t);
                    z=.217+.095*cos(q);
                }
                break;
            case Action::Host:{
                auto p=shelter(id,type,n);
                const double swerve=.653*t+.242*sin(t*1.46+.46*n)+bias;
                const double bound=type==19?.068:.088;
                const double anchor=type==19&&id==8?p.x-.045:p.x;
                x=anchor+bound*sin(swerve)+.004*sin(t*2.21)+.051*(n-.5);
                y=p.y-.043+.05*cos(swerve*1.08)+.041*sin(.471*t+n+.342);
                z=p.z+.076*cos(swerve);
                break;
            }
            case Action::Hover:{
                if(type==23){
                    auto p=shelter(id,type,n);
                    if(id==9){
                        p.x+=.073*(n%3);
                        p.y+=.037*(n%3);
                        p.z+=.094-.147*(n%3);
                    }
                    const double q=.47*t+bias;
                    x=p.x+.059*sin(q)+.094*(u-.5);
                    y=p.y-.076+.027*sin(q+.13)+.138*(w-.5);
                    z=p.z+.096*cos(q)+.113*(v-.5);
                }else if(type==14){
                    double q=.202*t+.21*sin(t*.88+bias)+bias;
                    x=env.x+.248*sin(q);y=.294+.115*cos(q*1.28)-.115*pulse(.471*t);
                    z=.126+.19*cos(q);
                }else{
                    const double q=.44*t+bias;
                    x=env.x+.079*sin(q)+.29*(v-.5);
                    y=env.y+.11+.036*sin(q+.31)+(w-.5)*.173;
                    z=.36*(u-.5)+.122*cos(q);
                    y+=.104*z;
                }
                break;
            }
            case Action::Glide:case Action::Cruise:{
                const bool tall=type==15||type==16;
                double q=sense*speed*(t+.28*sin(.49*t))*(tall?2.62:1.95)+bias;
                if(type==16)q=speed*2.84*t+.8+(u-.5)*1.69;
                x=env.x+(tall?.215:type==20?.294:.283)*sin(q)+.086*(v-.5);
                z=.009+.332*cos(q)+.229*(u-.38)+.068*sin(.37*t+bias);
                y=env.y+(s.zone==Zone::Upper?-.127:s.zone==Zone::Low?.138:.012)+
                   .125*sin(.821*q+.89*type)+.035*cos(.62*t+bias)+.199*(w-.5)+.108*z;
                if(type==27)y+=.138*pulse(.65*t+bias);
                break;
            }
            default:break;
        }
        if(s.action!=Action::Bottom && s.action!=Action::Graze && s.action!=Action::Host && s.zone!=Zone::Shelter){
            if(id==2||id==6||id==5)
                y-=(.043+.063*fade(.31,-.30,z))*fade(.18,.32,abs(x-.50))*fade(.4,.65,y);
            if(id==5){
                const double channel=fade(.17,.39,x)*fade(.89,.68,x);
                const double ridge=fade(.47,.66,x)*fade(.93,.81,x);
                // The front pass runs down the gap between stones. The
                // return arc can vanish briefly behind the right ridge.
                y+=.074*channel*fade(.12,.45,z)+.107*ridge*fade(.11,-.28,z)*fade(.26,.48,y);
            }
            if(id==7){
                // Arc above the coral crown. Fish in the foreground can
                // cross its face, those farther away travel over the lip.
                double ledge=fade(.365,.676,x)*fade(.995,.815,x);
                double rising=ledge*fade(.24,-.21,z);
                y-=.148*rising*fade(.182,.49,y);
                z+=.081*ledge;
            }
            if(id==8){
                y-=.106*fade(.43,.14,x)*fade(.35,.73,y);
                z+=.123*fade(.56,.27,x)*fade(.77,.32,y);
                // The left overhang extends farther into the water than
                // the distant shelf. Lead free swimmers past its front.
                z=mix(z,.352,.77*fade(.67,.279,x));
                y-=.074*fade(.712,.34,x)*fade(.45,.68,y);
                y-=.160*fade(.643,.875,x)*fade(.424,.708,y);
            }
            if(id==20){
                // Keep the full turning radius in depth. The blue tang
                // crests the shelf; the wrasse follows the low sandy gap.
                if(type==20){
                    x=.414+.862*(x-env.x);
                    const double shelf=fade(.42,.696,x);
                    y=mix(y,.19,.9*shelf);
                    z+=.078*shelf;
                }else if(type==27){
                    x=.393+.593*(x-env.x);
                    y=.598+.54*(y-.60);
                }else if(type==28){
                    x-=.071;
                }
            }
            if(id==21){
                const double bank=fade(.056,.245,abs(x-.482));
                y-=(.096+.171*bank)*fade(.377,.815,y);
                z+=.082*bank*fade(.30,.68,y);
            }
            if(id==9 && (type==27||type==28))
                y+=.095*fade(.48,.68,x)*fade(.18,-.28,z);
            if(id==0)y-=.108*fade(.30,.68,x)*fade(.40,.66,y);
        }
        return {x,y,z};
    }
    static bool bottom(int type){return species(type).zone==Zone::Floor;}
    static bool sheltered(int type){return species(type).zone==Zone::Shelter||type==25;}
    static double lengthFor(int type,int ordinal){
        const auto& spec=species(type);
        const double age=seed(type*79+ordinal,5);
        const bool smallSchool=spec.action==Action::School||spec.action==Action::Dart;
        return spec.length*(smallSchool?.86+.24*age:.91+.18*age)*(spec.action==Action::Bottom?.78:1.);
    }
    static double wall(double pos,double low,double high){
        const double margin=.04;
        if(pos<low+margin)return low+margin/(1.+(low+margin-pos)/margin);
        if(pos>high-margin)return high-margin/(1.+(pos-high+margin)/margin);
        return pos;
    }
    static Point toWorld(Point screen){
        const double scale=(exhibitEye-screen.z)/exhibitEye;
        return {(screen.x-.5)*ar*scale,(centre-screen.y)*scale,screen.z};
    }
    static Point toScreen(Point p){
        const double scale=exhibitEye/(exhibitEye-p.z);
        return {.5+p.x*scale/ar,centre-p.y*scale,p.z};
    }
    static Point direction(double yaw,double pitch){
        const double flat=cos(pitch);
        return {cos(yaw)*flat,sin(pitch),sin(yaw)*flat};
    }
    static Point lane(int id,int type,int ordinal,double time,double length){
        auto p=path(id,type,ordinal,time);
        const bool tall=type==15||type==16||type==23;
        const double side=.039+.404*length,top=.059+(tall?.70:.41)*length;
        p.x=wall(p.x,side,1.-side);
        p.y=wall(p.y,top,1.-top*.62);
        p.z=wall(p.z,-.46,.56);
        return toWorld(p);
    }
    struct Pose {Point p,velocity,acceleration;double heading,pitch,size,bank,advance;};
    static Pose lanePose(int id,int type,int ordinal,double time){
        const double size=lengthFor(type,ordinal),h=.065;
        const auto p=lane(id,type,ordinal,time,size);
        const auto before=lane(id,type,ordinal,time-h,size),after=lane(id,type,ordinal,time+h,size);
        const auto velocity=(after-before)*(1/(2*h));
        const auto acceleration=(after+before-p*2.)*(1/(h*h));
        const auto incoming=p-before,outgoing=after-p;
        const double heading=atan2(velocity.z,velocity.x);
        const double limit=bottom(type)?.64:.72;
        const double pitch=clip(atan2(velocity.y,hypot(velocity.x,velocity.z)),-limit,limit);
        const double bend=atan2(incoming.x*outgoing.z-incoming.z*outgoing.x,
                                incoming.x*outgoing.x+incoming.z*outgoing.z)/h;
        return {p,velocity,acceleration,heading,pitch,size,clip(bend,-3.4,3.4),velocity.length()};
    }
    static Pose steer(int id,int type,int ordinal,double time,double,double,double,double){
        auto pose=lanePose(id,type,ordinal,time);
        pose.p=toScreen(pose.p);
        return pose;
    }

    #include "ExhibitMotion.inc"

    template<int W> void shrimp(Tank<W>& tank,const Plan& plan,double seconds){
        for(int id=35;id<originalSpecies;id++)for(int n=0;n<plan.count[id];n++){
            const int key=id*79+n,slot=(id-35)*12+n;
            const double u=seed(key,3),v=seed(key,2),q=seed(key,0);
            double x=.073+.85*fractD(.618033989*slot+.18+.13*v);
            double y=.848+.087*u;
            if(plan.habitat==0&&slot%3==0){x=.26+.44*v;y=.70+.09*q;}
            if(plan.habitat==2&&slot%4==0){x=.20+.094*v;y=.56+.11*q;}
            if(plan.habitat==6)y=.827+.12*v;
            typename Tank<W>::Shrimp s{x,y,.012+.019*v,.012*q-.005,.051+.014*u,id-35};
            tank.Prawn(seconds+.21*n,s,n+2);
        }
    }
    static double fractD(double v){return v-floor(v);}
};
}
