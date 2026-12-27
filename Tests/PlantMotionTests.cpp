#include "../Source/Aquarium/Tank.hpp"
#include <cassert>
#include <memory>
#include <vector>
using namespace aquarium;

static void geometry() {
    const Plants::Root root{.51f,.74f,.32f,.16f};
    const PlantFlow now(root,2.3,12), later(root,5.1,12);
    assert(now.at(root.y)==0 && later.at(root.y)==0);
    assert(now.at(root.y+.01)==0);
    assert(abs(now.at(root.y-.001))<.000002);
    assert(abs(now.at(root.y-root.reach)-later.at(root.y-root.reach))>.005);
    const PlantFlow next(root,2.3+1./120.,12);
    assert(abs(now.at(root.y-root.reach)-next.at(root.y-root.reach))<.0003);
}

static void foreground() {
    constexpr int w=432,h=rowsFor(w);
    auto plants=std::make_unique<Plants>();
    plants->version=Plants::format;
    plants->backdrop=7;
    plants->rootCount=plants->strokeCount=1;
    plants->roots[0]={.50f,.74f,.34f,.18f};
    plants->strokes[0]={.50f,.74f,.018f,-.34f,.006f,.022f,0,.11f,0,
                       {23,61,38},{108,175,64},144,Plants::Ribbon,{}};
    assert(plants->valid());
    auto& stroke=plants->strokes[0];
    stroke.root=1;
    assert(!plants->valid());
    stroke.root=0;
    stroke.dy=-INFINITY;
    assert(!plants->valid());
    stroke.dy=-.34f;
    assert(plants->valid());

    auto tank=std::make_unique<Tank<w>>();
    tank->habitatID=garden;
    tank->plants=plants.get();
    std::vector<Site> bed(w*h,{13,31,33,0,-127,0});
    // A nearer boulder and a fitted substrate remain at their own depths.
    const int rockY=int(.61*h);
    for(int i=0;i<w;i++)bed[rockY*w+i]={54,61,64,code('#'),72,1};
    const int groundY=int(.76*h);
    for(int i=0;i<w;i++)bed[groundY*w+i]={32,52,29,code('.'),52,3};

    auto center=[&](int j){
        double weight=0,total=0;
        for(int i=0;i<w;i++)if(tank->waterDepth[j*w+i]==stroke.z){
            weight+=i;
            total++;
        }
        assert(total>0);
        return weight/total;
    };
    auto first=[&](double t){
        tank->time=t;
        tank->print({bed.data()},5);
        for(int i=0;i<w;i++){
            assert(tank->symbol[rockY*w+i]==code('#'));
            assert(abs(tank->waterDepth[rockY*w+i]-.72f)<1e-6);
            assert(tank->symbol[groundY*w+i]==code('.'));
        }
        return center(int(.47*h));
    };
    const double a=first(2.3);
    const double base=center(int(.729*h));
    const double b=first(5.1);
    assert(abs(a-b)>3);
    assert(abs(base-center(int(.729*h)))<1.01);
    const double replay=first(2.3);
    assert(a==replay);
}

static void distantBank() {
    constexpr int w=432,h=rowsFor(w);
    auto plants=std::make_unique<Plants>();
    plants->version=Plants::format;
    plants->backdrop=2;
    plants->rootCount=1;
    plants->strokeCount=2;
    plants->roots[0]={.44f,.72f,.14f,.09f};
    plants->strokes[0]={.44f,.72f,.018f,-.14f,.004f,0,.003f,-.242f,0,
                       {23,61,38},{108,175,64},144,Plants::Stem,{}};
    plants->strokes[1]={.45f,.65f,.034f,-.12f,.016f,0,0,-.239f,0,
                       {23,61,38},{108,175,64},144,Plants::Leaf,{}};
    assert(plants->valid());
    auto tank=std::make_unique<Tank<w>>();
    tank->habitatID=garden;
    tank->plants=plants.get();
    std::vector<Site> bed(w*h,{13,31,33,0,-127,0});
    tank->time=2.3;
    tank->print({bed.data()},2);
    assert(tank->bankEnd==2); // Keep the stem and its leaf together.
    const auto *cache=tank->plantedBank.get();
    assert(std::any_of(cache,cache+w*h,[](Site a){return a.tag==2;}));
    tank->time=5.1;
    tank->print({bed.data()},2);
    assert(tank->plantedBank.get()==cache);
    tank->plants=nullptr;
    tank->print({bed.data()},2);
    assert(!tank->plantedBank&&tank->bankEnd==0);
}

int main() {
    geometry();
    foreground();
    distantBank();
}
