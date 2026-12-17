#include "Sunrise.hpp"
#include "Catalog.hpp"
#include <cassert>
#include <cstring>
#include <chrono>
#include <cstdio>
#include <limits>

using Frame=std::vector<Glyph>;
using namespace harbour;
static bool same(const Frame& a,const Frame& b){
    return a.size()==b.size() && !std::memcmp(a.data(),b.data(),a.size()*sizeof(Glyph));
}
int main(){
    // 2026-03-20, near the equinox. The +120 degree site sees the rising
    // limb on the previous UTC date. No DST offset or device zone is needed.
    double noon=1774008000.;
    double base=std::floor(noon/86400.)*86400.;
    assert(std::abs(sunrise({0,0},noon)-base-6*3600)<600);
    double east=sunrise({0,120},base+4*3600);
    assert(east<base && std::abs(east-base+2*3600)<600);
    assert(east==sunrise({0,120},east+1));
    assert(std::isnan(sunrise({90,0},base)));
    assert(std::isnan(sunrise({0,190},base)));
    assert(visit(-1).reveal==0 && visit(0).reveal==0 && visit(600).reveal==0);
    assert(visit(15).reveal==1 && visit(585).reveal==1);
    assert(visit(7.5).reveal==visit(592.5).reveal && visit(7.5).reveal==.5f);
    assert(visit(30).wing!=visit(31).wing && visit(NAN).reveal==0);
    assert(isPainting(Mode::Sunrise) && int(Mode::Sunrise)==5 && int(Mode::Starry)==4);
    for(auto band:water::bands){
        double k=water::wavenumber(band.cycles), w=band.cycles*double(water::turn)/wavePeriod;
        assert(std::abs(w*w-water::gravity*k*std::tanh(k*water::depth))<1e-6);
    }
    Sunrise s;
    assert(s.draw(1920,0).empty());
    s.setSource("Assets/Sunrise/Impression.jpg");
    Frame key=s.draw(1920,waveKeySecond);
    assert(key.size()==575*202);
    assert(same(key,s.draw(1920,goldenFraction*wavePeriod)));
    assert(same(key,s.draw(1920,waveKeySecond-2*wavePeriod)));
    assert(same(key,s.draw(1920,waveKeySecond,visit(601))));
    Frame wings=s.draw(1920,waveKeySecond,{1,1,0});
    Frame folded=s.draw(1920,waveKeySecond,{1,0,0});
    int changed=0,motion=0;
    for(size_t i=0;i<key.size();i++){
        auto &p=key[i].position;
        assert(!std::memcmp(&p,&wings[i].position,12));
        if(std::memcmp(&key[i],&wings[i],sizeof(Glyph))){
            ++changed;
            assert(std::hypot(p.x-(960+139*1.08),p.y-309*1.08)<57.);
        }
        motion+=wings[i].position.w!=folded[i].position.w;
    }
    assert(changed>100 && motion>30);
    assert(!same(key,s.draw(1920,waveKeySecond,{0,0,.5f})));
    Frame first=s.draw(1920,0);
    assert(same(first,s.draw(1920,wavePeriod)));
    assert(same(first,s.draw(1920,wavePeriod,rehearsal(wavePeriod))));
    assert(same(first,s.draw(1920,0,rehearsal(0))));
    // The former 3, 6 and 9 cycle trains replayed the open water three
    // times per painting. Check both sides, away from wakes and sunlight.
    for(int p=0;p<8;p++){
        double t=p*wavePeriod/8;
        Frame waterA=s.draw(1920,t);
        const auto &waterB=s.draw(1920,t+wavePeriod/3);
        int total=0,repeated=0;
        for(int j=116;j<190;j++) for(int i=10;i<550;i++){
            if(i>118 && i<390)continue;
            int k=j*575+i;
            total++;
            repeated+=waterA[k].position.w==waterB[k].position.w && waterA[k].ink.w==waterB[k].ink.w;
        }
        assert(repeated<total/10);
    }
    Frame prev=first;
    int smallest=int(first.size()),largest=0,seam=0,refs=0;
    auto tick=std::chrono::steady_clock::now();
    for(int n=1;n<=388;n++){
        double time=n<240?n/24.:10.+(n-240)*(wavePeriod-10)/148.;
        const auto &next=s.draw(1920,time);
        assert(next.size()==first.size());
        int changes=0;
        for(size_t k=0;k<next.size();k++){
            auto &g=next[k];
            assert(!std::memcmp(&g.position,&first[k].position,3*sizeof(float)));
            assert(g.position.w>=0 && g.position.w<=94 && g.position.w==std::floor(g.position.w));
            assert(g.ink.w>=0 && g.ink.w<=16777215 && simd_reduce_min(g.ink)>=0);
            changes+=g.position.w!=prev[k].position.w;
        }
        if(n<388){
            smallest=std::min(changes,smallest);largest=std::max(changes,largest);
        }else seam=changes;
        refs+=same(next,key);
        prev=next;
    }
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-tick).count()/388.;
    assert(smallest>100 && seam>.6*smallest && seam<1.4*largest && refs==1);
    printf("Sunrise | %zu fixed cells, 388 frames, %d golden frame, changes %d..%d, seam %d, %.2f ms/frame with tests\n",first.size(),refs,smallest,largest,seam,ms);
    puts("Harbour | dispersion relation and eight open-water comparisons at a third of the loop OK");
    printf("Dawn | %d solar cells changed, %d beating glyphs, steady disc centre, 600 s visit and UTC day boundary OK\n",changed,motion);
    for(float span:{1440.f,1080.f,704.f,2520.f}){
        Frame alt=s.draw(span,10,visit(42));
        assert(!alt.empty() && same(alt,s.draw(span,10+wavePeriod,visit(42))));
    }
    assert(same(key,s.draw(1920,10)));
}
