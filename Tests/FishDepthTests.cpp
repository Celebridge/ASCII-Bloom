#include "Aquarium/Exhibit.hpp"
#include <cassert>
#include <cstdio>

using namespace aquarium;
constexpr int columns=432;
using Scene=Tank<columns>;

struct Footprint {
    int first=Scene::N,last=0,count=0;
    double light=0;
    int width()const{return last-first+1;}
};

static Footprint project(Scene& tank,int type,double z,double yaw,bool rock=false){
    tank.customStock=true;tank.layout=species(type).marine?9:5;tank.number=1;tank.time=4.5;
    for(int k=0;k<Scene::N;k++){
        tank.rgb[3*k]=.023;tank.rgb[3*k+1]=.055;tank.rgb[3*k+2]=.078;
        tank.waterDepth[k]=rock&&k%columns>=columns/2?.06f:-1.f;
        tank.symbol[k]=0;
    }
    auto& f=tank.shoal[0];f={};
    f.type=type;f.L=.145;f.beat=.57;f.spread=.40;f.bias=.32;f.roll=.04;
    tank.place(f,.50,.45,z,yaw,.045);
    tank.schools();
    Footprint print;
    for(int k=0;k<Scene::N;k++){
        if(!tank.occupied[k] || tank.symbol[k]==0)continue;
        const int column=k%columns,pixel=3*k;
        print.first=std::min(print.first,column);
        print.last=std::max(print.last,column);
        print.light+=.25*tank.rgb[pixel]+.55*tank.rgb[pixel+1]+.20*tank.rgb[pixel+2];
        print.count++;
    }
    assert(print.count>0);
    print.light/=print.count;
    return print;
}

static void checkPerspective(){
    auto tank=std::make_unique<Scene>();
    for(int type:{10,12,20,50,51}){
        const auto far=project(*tank,type,-.38,0);
        const auto middle=project(*tank,type,0.,0);
        const auto near=project(*tank,type,.43,0);
        const auto turning=project(*tank,type,.43,pi*.5);
        assert(near.width()>1.70*far.width() && near.width()<2.20*far.width());
        assert(near.width()>1.32*middle.width() && middle.width()>1.19*far.width());
        assert(near.count>2.72*far.count && near.light>far.light+.035);
        assert(turning.width()<.59*near.width() && turning.count>.10*near.count);
        printf("Species %d at 432 columns, far/middle/near silhouette: %d/%d/%d\n",
            type,far.width(),middle.width(),near.width());
    }
    const auto far=project(*tank,10,-.38,0);
    const auto behindRock=project(*tank,10,-.38,0,true);
    const auto near=project(*tank,10,.43,0);
    const auto inFrontOfRock=project(*tank,10,.43,0,true);
    assert(behindRock.last<columns/2 && behindRock.count<.76*far.count);
    assert(inFrontOfRock.width()==near.width() && inFrontOfRock.count==near.count);

    const Scene::FishInk silver{.76,.76,.76};
    const auto distance=Scene::waterPath(-.40);
    const auto sea=Scene::throughWater(silver,Scene::waterLight(9),distance);
    const auto forest=Scene::throughWater(silver,Scene::waterLight(6),distance);
    assert(sea.blue>sea.red+.17 && forest.red>forest.blue+.13);
}

static void checkTravel(){
    for(int type:{10,11,30})for(int n=0;n<5;n++){
        auto last=Exhibit::lanePose(5,type,n,0);
        double nearest=last.p.z,farthest=last.p.z;
        for(int i=1;i<=34*hz;i++){
            const auto pose=Exhibit::lanePose(5,type,n,i/double(hz));
            const auto point=Exhibit::toScreen(pose.p),from=Exhibit::toScreen(last.p);
            const auto forward=Exhibit::direction(pose.heading,pose.pitch);
            const auto ahead=Exhibit::toScreen(pose.p+forward*.002);
            const auto step=pose.p-last.p;
            assert(step.length()<.011 && step.dot(forward)>.63*step.length());
            assert(abs(remainder(pose.heading-last.heading,tau))<.13);
            const double d=hypot(point.x-from.x,point.y-from.y);
            if(d>.0012){
                const double direction=hypot(ahead.x-point.x,ahead.y-point.y);
                assert((point.x-from.x)*(ahead.x-point.x)+(point.y-from.y)*(ahead.y-point.y)>.16*d*direction);
            }
            assert((Exhibit::toWorld(point)-pose.p).length()<1e-12);
            nearest=max(nearest,pose.p.z);farthest=min(farthest,pose.p.z);
            last=pose;
        }
        // Each swimmer crosses the depth of its habitat. An ordinal sets
        // a lane within the school and does not fix its apparent size.
        assert((exhibitEye-farthest)/(exhibitEye-nearest)>1.50);
    }
    for(double time=0.;time<27.;time+=.037){
        const auto floor=Exhibit::toScreen(Exhibit::lanePose(5,7,0,time).p);
        assert(floor.y>.831 && floor.y<.943);
    }
    puts("Projected and world headings track the route through depth; bottom fish remain over the bed.");
}

int main(){
    checkPerspective();
    checkTravel();
}
