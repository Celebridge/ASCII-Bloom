#include "Aquarium/Playback.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include <fstream>
#include <compression.h>
using namespace aquarium;

static void load(const std::string& name,void *data,size_t length){
    std::ifstream in("build/Aquariums/"+name+".lzfse",std::ios::binary);assert(in.good());
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(in),{});
    assert(compression_decode_buffer(static_cast<uint8_t*>(data),length,bytes.data(),bytes.size(),nullptr,
        COMPRESSION_LZFSE)==length);
}
struct Patch {
    double x,y;
    double low=1.e20,high=-1.e20,last=-1,step=0;
    double sample(const Frame &frame){
        const int w=frame.columns,h=frame.rows;
        const int u=int(w*x),v=int(h*y);
        int n=0;double sum=0;
        for(int j=v-1;j<=v+1;j++)for(int i=u-3;i<=u+3;i++){
            assert(j>=0&&j<h&&i>=0&&i<w);
            auto c=frame.cells+4*(w*j+i);
            sum+=.213*c[1]+.715*c[2]+.072*c[3];n++;
        }
        double value=sum/n;
        low=std::min(low,value);high=std::max(high,value);
        if(last>=0)step=std::max(step,std::abs(value-last));
        return last=value;
    }
};
static void check(int key){
    constexpr int w=576,h=rowsFor(w);
    auto p=emptyPlan(key);
    auto view=painter(Mode::Studio,w,key);
    auto plants=std::make_unique<Plants>();
    std::vector<Site> cells(w*h);
    load("grid-"+std::to_string(key)+"-576",cells.data(),cells.size()*sizeof(Site));
    load("plants-"+std::to_string(key),plants.get(),sizeof(Plants));assert(plants->valid());
    view->setPlan(p);view->setPlants(plants.get());assert(view->scenery(cells.data(),nullptr));
    std::array<std::vector<Patch>,3> zones;
    for(int i=0;i<19;i++)for(int j=0;j<4;j++){
        zones[0].push_back({.15+i*.037,.02+.023*j});
        zones[1].push_back({.27+i*.025,.19+.063*j});
        zones[2].push_back({.381+i*.014,.781+.05*j});
    }
    std::array<double,3> last{-1,-1,-1},worst{};
    for(int n=0;n<144;n++){
        auto frame=view->draw(n/24.,{},{},{});
        for(int zone=0;zone<3;zone++){
            auto &array=zones[zone];
            double avg=0;
            for(auto &point:array)avg+=point.sample(frame);
            avg/=array.size();
            if(last[zone]>=0)worst[zone]=std::max(worst[zone],std::abs(avg-last[zone]));
            last[zone]=avg;
        }
    }
    for(int group=0;group<3;group++){
        std::vector<double> span;
        for(const auto& p:zones[group])span.push_back(p.high-p.low);
        std::sort(span.begin(),span.end());
        double typical=span[span.size()/2],upper=span[span.size()*9/10];
        printf("Spring %d, %s: local range p50 %.2f p90 %.2f, largest mean step %.2f\n",
               key,group==0?"surface":group==1?"rays":"sand",typical,upper,worst[group]);
        // Enough local change to see the sun travel. No tank-wide flashing.
        assert(typical>1. && upper>3. && worst[group]<8.);
    }
    for(int k=42;k<50;k++){
        auto one=emptyPlan(key);assert(change(one,k,1));view->setPlan(one);
        constexpr double longClock=1000000.2;
        auto first=view->draw(longClock,{},{},{});
        const auto bytes=std::vector<uint8_t>(first.cells,first.cells+4*w*h);
        auto next=view->draw(longClock+1./48,{},{},{});
        assert(!std::equal(bytes.begin(),bytes.end(),next.cells));
        auto replay=view->draw(longClock,{},{},{});
        assert(std::equal(bytes.begin(),bytes.end(),replay.cells));
    }
}
int main(){
    static_assert(sizeof(PortraitBed<864>)<sizeof(Tank<864>)/3);
    for(int key:{12,13})check(key);
    for(int id=0;id<8;id++){
        auto k=fin::Kind(id);
        for(double t:{-3.,3.,719.999,1234567.125,834665909.}){
            auto a=fin::tour(t,k),b=fin::tour(t+1./48.,k);
            assert(std::isfinite(a.yaw)&&a.centreX>.28f&&a.centreX<.72f);
            assert(a.beat!=b.beat&&a.time!=b.time);
        }
    }
    puts("All portrait clocks, sunlit water layers and exact resampling passed.");
}
