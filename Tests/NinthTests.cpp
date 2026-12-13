#include "Ninth.hpp"
#include "Inscription.hpp"
#include "Starry.hpp"
#include <cstdio>
#include <cstring>
#include <cassert>
#include <string>
using namespace ninth;
using Frame=std::vector<Glyph>;
std::string row(const Frame& f,int x0,int y0,int w,int split,int y) {
    std::string text; text.resize(w*split,'?');
    for(auto &g:f){
        if(fabs(g.position.z*split-1080.f/rows)>.001)continue;
        float j=g.position.y*rows/1080.f-y0;
        if(int(floorf(j*split))!=y)continue;
        float u=(g.position.x-960)*rows/(.625f*1080.f)+cols/2+.5f-x0;
        int i=int(floorf(u*split));
        if(i>=0&&i<w*split)text[i]=char(g.position.w+32);
    }
    return text;
}
int main(){
    Starry s;
    s.setSource("Assets/Starry/StarryNight.jpg");
    Layer l;
    // Other aspect ratios must pass through without shifting the artwork.
    for(float width : {1080.f, 1728.f, 2520.f}) {
        const auto &alternate=s.draw(width,10.);
        assert(!alternate.empty());
        assert(&l.draw(alternate,sample(15.))==&alternate);
    }
    auto &base=s.draw(1920,10.);
    Frame ref=l.draw(base,sample(30.0));
    assert(ref.size()==size_t(cols*rows+6*3*3));
    auto away=l.draw(base,sample(0.));
    auto back=l.draw(base,sample(43.));
    assert(!memcmp(away.data(),back.data(),ref.size()*sizeof(Glyph)));
    for(int k=0;k<2;k++){
        assert(row(ref,264,173,6,2,1+2*k).substr(1,10)==inscriptionData::names[k]);
        assert(row(away,264,173,6,2,1+2*k).find(inscriptionData::names[k])==std::string::npos);
    }
    // A present-day letter has the exact geometry and two colours of the
    // original cell. No additional glyphs or rectangle under the text.
    std::vector<char> text(base.size(),0);
    unsigned changed=0,count=0;
    for(size_t line=0;line<std::size(inscriptionData::sites);line++){
        auto at=inscriptionData::sites[line];
        auto phrase=inscriptionData::story[line];
        for(int j=0;phrase[j];++j){
            int k=at.row*cols+at.col+j;
            assert(!text[k]);text[k]=phrase[j];++count;
            assert(ref[k].position.w==phrase[j]-32);
            assert(!memcmp(&base[k],&away[k],sizeof(Glyph)));
            changed+=ref[k].position.w!=base[k].position.w;
        }
    }
    for(int n=0;n<776;n++){
        auto &field=s.draw(1920,n*wavePeriod/776);
        for(size_t k=0;k<text.size();++k)if(text[k])assert(!memcmp(&field[k],&base[k],sizeof(Glyph)));
    }
    printf("Inscription: %u characters, %u substitutions. Original ink and ground, stationary across 776 phases.\n",count,changed);
    Passage interrupted;
    interrupted.present(Stage::Locked,4);
    for(int i=1;i<59;i++){
        double at=4.+i*.18;auto before=interrupted.frame(at);
        interrupted.present(i%2?Stage::Desktop:Stage::Locked,at);
        auto after=interrupted.frame(at);
        assert(fabs(before.trip-after.trip)<1e-6);
        assert(fabs(pose(before).spot.x-pose(after).spot.x)<1e-5);
        assert(fabs(pose(before).spot.y-pose(after).spot.y)<1e-5);
    }
    int checked=0,lit=0;
    for(int i=0;i<duration*30;i++){
        double t=i/30.;
        auto &raw=s.draw(1920,7.5+t*.5);
        auto p=sample(t);
        auto &a=l.draw(raw,p);
        assert(a.size()==ref.size());
        auto butterfly=pose(p);
        assert(butterfly.spot.x>10&&butterfly.spot.x<cols-10&&butterfly.spot.y>6&&butterfly.spot.y<rows-10);
        if(butterfly.flight>.75f)++lit;
        for(size_t k=0;k<a.size();k++){
            assert(!memcmp(&a[k].position,&ref[k].position,3*sizeof(float)));
            assert(a[k].position.w>=0&&a[k].position.w<=94);
            if(k<raw.size() && text[k]){
                auto original=raw[k];original.position.w=a[k].position.w;
                assert(!memcmp(&a[k],&original,sizeof(Glyph)));
                if(butterfly.light==1)assert(a[k].position.w==text[k]-32);
                if(butterfly.light==0)assert(a[k].position.w==raw[k].position.w);
            }
            if(k<raw.size() && k%cols>=260 && k%cols<=274 && k/cols>=168 && k/cols<=171
                    && butterfly.spot.y<155)assert(!memcmp(&a[k],&raw[k],sizeof(Glyph)));
            if(k<raw.size() && k/cols>=165 && (k%cols>=279||k%cols<242))assert(!memcmp(&a[k],&raw[k],sizeof(Glyph)));
        }
        if(t>=homeAt)assert(!memcmp(a.data()+cols*rows,away.data()+cols*rows,(a.size()-cols*rows)*sizeof(Glyph)));
        ++checked;
    }
    assert(lit>500);
    Passage steady;
    steady.present(Stage::Locked,0);
    steady.present(Stage::Locked,3.);
    steady.present(Stage::Idle,6.);
    assert(steady.frame(8.).trip==0);
    steady.present(Stage::Desktop,9.);
    steady.present(Stage::Desktop,20.);
    assert(steady.frame(36.).trip==1 && steady.frame(3600.).trip==1);
    printf("%zu fixed cells x %d frames | flight: %d | two names, four original-grid lines, landing, dark after return, 58 reversals and other house windows OK\n",ref.size(),checked,lit);
}
