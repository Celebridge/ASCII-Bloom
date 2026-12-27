#pragma once
#include "Aquarium/Track.hpp"
#include <array>
#include <memory>
#include <vector>

namespace aquarium {
// Two valid orbits can be on opposite sides of a branch when the clock
// wraps. Find a single shallow arc for the join, offline. The live player
// applies just three multiplies per fish and keeps the original timing.
inline void fitReefHandoff(ReefCourse& course){
    struct Knot {
        float x,y,z,r,bow;
    };
    std::array<std::vector<Knot>,maxSchool> knots;
    Track track;
    track.reef=&course.obstacles;
    for(int tick=0;tick<overlap;tick+=2){
        School group;
        track.sample(group,course.path,haoliang,double(season+tick)/hz);
        const double w=fade(0.,overlap,tick);
        for(int i=0;i<group.number;i++){
            const auto& f=group.shoal[i];
            // Sample the larger of the two fish shapes. The same group
            // can supply either species when the user changes the stock.
            for(double t:{-.69,-.51,-.32,-.14,0.,.16,.336}){
                const double d=t*f.L*1.13;
                const double r=(t<-.475?.07:t>.30?.079:.15)*f.L+.007;
                knots[i].push_back({float(f.x+f.ux*d),float(f.y+f.uy*d),float(f.z+f.uz*d),float(r),float(4*w*(1-w))});
            }
        }
    }
    for(int i=0;i<maxSchool;i++){
        auto clearance=[&](ReefSpace::Bend b,double best){
            double margin=1;
            for(const auto& q:knots[i]){
                const double x=q.x+q.bow*b.x,y=q.y+q.bow*b.y,z=q.z+q.bow*b.z;
                const double m=shoalEye/(shoalEye-z);
                for(const auto& view:{scadView,fusilierView}){
                    const double u=.5+view.width*x*m/ar;
                    const double v=view.centre-view.height*y*m;
                    const double d=course.obstacles.read(u,v,z*exhibitEye/shoalEye).gap-q.r*m;
                    // Avoid bending an otherwise valid join out of the tank.
                    margin=min(margin,min(d,1.01-v,u+.009),min(v+.009,1.01-u));
                    if(margin<=best)return margin;
                }
            }
            return margin;
        };
        auto& bend=course.obstacles.bridge[i];
        double best=clearance({},-2.);
        if(best>=0.)continue;
        for(double reach:{.038,.075,.12,.18,.255,.34,.44,.54}){
            for(int a:{0,-1,1})for(int b:{0,1,-1})for(int c:{0,-1,1}){
                if(!(a||b||c))continue;
                double k=reach/sqrt(double(a*a+b*b+c*c));
                if(abs(k*b)>.39)continue;
                ReefSpace::Bend option{float(k*a),float(k*b),float(k*c)};
                const double room=clearance(option,best);
                if(room>best){best=room;bend=option;}
            }
            if(best>=0.)break;
        }
    }
}
}
