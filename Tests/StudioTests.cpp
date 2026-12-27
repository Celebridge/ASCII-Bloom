#include "Aquarium/Playback.hpp"
#include "Aquarium/Care.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <vector>
#include <compression.h>
#include <set>

using namespace aquarium;
static void checkPresets(){
    int entries=0,places=0;
    std::array<int,speciesCount> represented{};
    for(int i=0;i<habitatCount;i++){
        Plan p=emptyPlan(i),saved=recommended(i),decoded;
        assert(valid(p)&&valid(saved)&&saved.total());
        const size_t bytes=i<10?87:blueWater(i)?110:106, header=i<10?3:6;
        assert(encode(p).size()==bytes&&decode(encode(p),decoded)&&decoded==p);
        assert(decode(encode(saved),decoded)&&decoded==saved);
        for(int j=-1;j<=speciesCount;j++){
            auto q=p;
            const bool allowed=available(j)&&reason(p,j,false)==nullptr;
            int amount=suggestedAdd(q,j);
            assert(allowed==(amount>0));
            if(allowed){
                represented[j]++;
                assert(change(q,j,amount)&&valid(q));
                assert(encode(q).size()==(pelagic(j)?110:bytes)&&decode(encode(q),decoded)&&decoded==q);
                assert(change(q,j,-amount)&&q==p);
                places++;
            }else{
                assert(!change(q,j,1)&&q==p);
            }
            if(!available(j))continue;
            if(habitat(i).marine!=species(j).marine){
                assert(!allowed);
                Plan foreign=p;foreign.count[j]=1;
                assert(!valid(foreign)&&encode(foreign).empty());
                auto wire=encode(p);
                if(header+j*2+1>=wire.size())continue; // v1 has no portrait slots
                wire[header+j*2+1]='1';
                decoded=saved;
                assert(!decode(wire,decoded)&&decoded==saved);
            }
            for(int k=0;k<speciesCount;k++){
                auto both=p;
                bool ok=change(both,j,1);
                auto prior=both;
                if(!change(both,k,1))assert(prior==both);
                assert(valid(both));
                if(ok&&((dragon(k)&&dragon(j))||(betta(k)&&betta(j))))assert(both.total()==1);
            }
        }
        // A bad future schema and arbitrary bytes cannot overwrite a draft.
        auto wire=encode(saved);decoded=saved;
        wire[1]='4';assert(!decode(wire,decoded)&&decoded==saved);
        wire=encode(saved);
        if(i>=10){
            for(int index:{2,3,4,5}){
                // Both 10 and 19 are real layouts now. A bad units digit
                // must be non-numeric rather than selecting a valid sibling.
                auto broken=wire;broken[index]=index==3?'x':'9';
                assert(!decode(broken,decoded)&&decoded==saved);
            }
            auto future=wire;future[2]='2';future[3]='2';
            assert(!decode(future,decoded)&&decoded==saved);
            auto other=wire;other[2]='0';
            assert(!decode(other,decoded)&&decoded==saved);
        }
        assert(!decode("",decoded)&&!decode(encode(saved)+"a",decoded));
        wire=encode(saved);wire[6]='\0';assert(!decode(wire,decoded));
        uint32_t seed=1368;
        for(int n=0;n<2000;n++){
            seed=1664525u*seed+1013904223u;
            int id=int((seed>>5)%(speciesCount+3))-1;
            int delta=int((seed>>12)%11)-5;
            Plan prior=p;
            if(!change(p,id,delta))assert(p==prior);
            assert(valid(p)&&decode(encode(p),decoded)&&decoded==p);
        }
    }
    for(int i=0;i<speciesCount;i++)if(available(i)){assert(represented[i]>0);entries++;}
    assert(entries==49);
    for(int i=12;i<habitatCount;i++)if(bettaHabitat(i))for(int f=0;f<3;f++)for(int l=0;l<3;l++){
        Plan p=emptyPlan(i),q;p.framing=f;p.illumination=l;
        for(int n=42;n<bettaEnd;++n){
            assert(change(p,n,1)&&bettaIn(p)==n&&p.total()==1);
            assert(p.framing==f&&p.illumination==l&&decode(encode(p),q)&&p==q);
            assert(!change(p,14,1)&&!change(p,33,1)&&!change(p,39,1));
        }
    }
    auto glass=emptyPlan(4);
    for(int i:{32,34,33,32}){
        assert(change(glass,i,1));assert(dragonIn(glass)==i&&glass.total()==1);
    }
    auto swim=recommended(3);
    assert(change(swim,10,72-swim.total()) && swim.total()==72);
    assert(!change(swim,11,1) && !change(swim,10,1));
    auto p=emptyPlan(2);assert(change(p,14,1)&&!change(p,13,1)&&!change(p,14,1));
    assert(!change(p,3,INT32_MAX)&&!change(p,3,INT32_MIN));
    auto none=emptyPlan(-1);assert(!valid(none)&&encode(none).empty());
    printf("%d exhibits, %d entries, %d eligible combinations. Water restrictions and stock round-trips OK.\n",
           habitatCount,entries,places);
}

static void checkCare(){
    care::Port port;
    auto p=recommended(7);
    care::Animal clown{7,19,0};
    assert(clown.present(p)&&!port.appetite(p,clown)&&!port.maintenance(p));
    auto prior=encode(p);
    assert(!port.perform(p,{care::Request::Feed,7,clown}));
    assert(!port.perform(p,{care::Request::Clean,7,std::nullopt}));
    assert(encode(p)==prior);
    puts("Care hooks unbound. No clock, requests or save mutation.");
}

static void checkMotion(){
    double peak=0;
    for(int h=0;h<habitatCount;h++)for(int i=0;i<speciesCount;i++){
        auto p=emptyPlan(h);
        if(!change(p,i,1)||species(i).action==Action::Shrimp||dragon(i)||betta(i))continue;
        auto last=Exhibit::steer(h,i,0,0,0,0,0,0);
        for(int n=1;n<=24*48;n++){
            auto a=Exhibit::steer(h,i,0,n/24.,0,0,0,0);
            assert(a.p.x>0&&a.p.x<1&&a.p.y>0&&a.p.y<1);
            assert(std::isfinite(a.p.z)&&std::isfinite(a.pitch)&&std::isfinite(a.bank));
            double d=std::abs(std::remainder(a.heading-last.heading,tau));
            assert(d<.4);peak=std::max(peak,d);last=a;
        }
    }
    printf("Maximum sampled turn %.2f degrees per 24 Hz sample.\n",peak*360/tau);
}

static void readGeometry(const char *path,void *dest,size_t bytes){
    std::ifstream in(path,std::ios::binary);assert(in.good());
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(in),{}};
    assert(compression_decode_buffer(static_cast<uint8_t*>(dest),bytes,data.data(),data.size(),nullptr,COMPRESSION_LZFSE)==bytes);
}
static void checkRender(){
    int runs=0;
    auto current=std::make_unique<Route>();
    readGeometry("build/Aquariums/route-4.lzfse",current.get(),sizeof(Route));
    assert(current->valid(School::capacity));
    for(int i=0;i<habitatCount;i++){
        std::unique_ptr<ReefCourse> course;
        if(reefRun(i)){
            course=std::make_unique<ReefCourse>();
            const auto file="build/Aquariums/course-"+std::to_string(i)+".lzfse";
            readGeometry(file.c_str(),course.get(),sizeof(*course));
            assert(course->valid(i));
        }
        for(int w:{432,576,720,864,1008,1152}){
            auto r=painter(Mode::Studio,w,i);
            assert(r);
            auto plan=emptyPlan(i);r->setPlan(plan);
            int key=backdrop(i),cells=w*rowsFor(w);
            std::vector<Site> field;
            std::unique_ptr<Plants> plants;
            if(key>=0){
                char name[80];snprintf(name,sizeof(name),"build/Aquariums/grid-%d-%d.lzfse",key,w);
                if(key==6){
                    size_t bytes=0;auto p=r->river(bytes);
                    readGeometry(name,p,bytes);
                }else{
                    field.resize(cells);readGeometry(name,field.data(),cells*sizeof(Site));
                    if(i==20){
                        // The rock and the depth field must agree about
                        // the through-hole, even on the coarsest grid.
                        const int rows=rowsFor(w);
                        assert(field[int(.793*rows)*w+int(.858*w)].tag==0);
                        assert(field[int(.769*rows)*w+int(.786*w)].tag==1);
                        for(int z=0;z<88;z++)
                            assert(course->obstacles.read(.858,.793,-.60+.012*z).gap>.04);
                        std::set<int> depths;
                        for(int y=0;y<rows*.507;y++)for(int x=int(w*.73);x<w;x++){
                            const auto& s=field[y*w+x];
                            if(s.tag==2)depths.insert(s.depth);
                        }
                        assert(depths.size()>20&&*depths.begin()<0&&*depths.rbegin()>15);
                    }
                }
                if(course)r->setReef(&course->obstacles);
                auto path=course?&course->path:usesSchool(i)?current.get():nullptr;
                assert(r->scenery(field.empty()?nullptr:field.data(),path));
                if(key==2 || key==7 || key==11 || key==12 || key==13){
                    plants=std::make_unique<Plants>();
                    snprintf(name,sizeof(name),"build/Aquariums/plants-%d.lzfse",key);
                    readGeometry(name,plants.get(),sizeof(Plants));
                    assert(plants->valid() && plants->backdrop==unsigned(key));
                    r->setPlants(plants.get());
                }
            }
            auto empty=r->draw(14.18,{}, {},{});
            assert(empty.columns==w&&empty.rows==rowsFor(w)&&empty.cells);
            const std::vector<uint8_t> before(empty.cells,empty.cells+cells*4);
            auto draw=[&](Plan p,double t){
                r->setPlan(p);auto pixels=r->draw(t,{}, {},{});
                assert(pixels.cells!=nullptr);
                for(int k=0;k<cells;k++)assert(pixels.cells[4*k]<95);
                ++runs;
                return std::vector<uint8_t>(pixels.cells,pixels.cells+cells*4);
            };
            auto stock=recommended(i);
            auto fish=draw(stock,14.18);
            assert(fish!=before&&draw(stock,14.18)==fish);
            if(bettaHabitat(i)){
                auto light=stock;
                light.illumination=(light.illumination+1)%3;
                assert(draw(light,14.18)!=fish);
                auto small=stock;
                small.framing=0;
                assert(draw(small,14.18)!=fish&&draw(stock,14.18)==fish);
                auto distant=draw(stock,924587.125);
                auto later=draw(stock,924587.125+1./48.);
                assert(distant!=later);
            }
            assert(draw(stock,14.78)!=fish);
            assert(draw(plan,14.18)==before);
            if(w==576)for(int id=0;id<speciesCount;id++){
                Plan one=plan;
                if(!change(one,id,1))continue;
                auto brought=draw(one,14.18);
                // The risk of complete occlusion is checked over a second pose too.
                if(brought==before)assert(draw(one,19.18)!=draw(plan,19.18));
            }
            assert(draw(stock,924587.125)!=before);
        }
    }
    printf("All 132 scene/density pairs and %d renders passed, including empty tanks and individual residents.\n",runs);
}
int main(){checkPresets();checkCare();checkMotion();checkRender();}
