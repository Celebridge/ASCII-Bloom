#include "Scene.hpp"
#include "Catalog.hpp"
#include "Ninth.hpp"
#include "Inscription.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
    static_assert(std::size(catalog)==12);
    for(auto item:catalog)assert(item.period==scenePeriod(item.mode));
    for(unsigned bits=0;bits<1024;bits++){
        Density legacy{bits};
        assert(legacy.get(Mode::Dragons)==1 && legacy.get(Mode::Crane)==1);
        legacy.set(Mode::Dragons,3);legacy.set(Mode::Crane,0);
        assert((legacy.bits&1023)==bits);
    }
    for(int i:{-1,0,1,14,100})assert(restoredMode(i)==Mode::BlackHole);
    for(unsigned bits=0;bits<(1u<<14);bits++){
        Density legacy{bits};
        for(auto mode:{Mode::Amber,Mode::Creek,Mode::Garden,Mode::Arowana,Mode::Haoliang}){
            assert(legacy.get(mode)==1);
            legacy.set(mode,3);
        }
        assert((legacy.bits&0x3fff)==bits);
    }
    for(const auto& a:catalog){
        assert(restoredMode(int(a.mode))==a.mode);
        for(const auto& b:catalog)if(a.mode!=b.mode){
            assert(strcmp(a.id,b.id)!=0 && strcmp(a.poster,b.poster)!=0);
        }
    }
    Density defaults;
    assert(defaults.inkColumns()==864);
    for(auto spec:catalog)for(int level=0;level<4;level++){
        Density prefs=defaults;
        prefs.set(spec.mode,level);
        Density loaded{prefs.bits};
        for(auto other:catalog)assert(loaded.get(other.mode)==(spec.mode==other.mode?level:defaults.get(other.mode)));
    }
    Scene s;
    s.setSunriseSource("Assets/Sunrise/Impression.jpg");
    s.setStarrySource("Assets/Starry/StarryNight.jpg");
    s.setWaveSource("Assets/Kanagawa/DP130155.jpg");
    for(auto mode:{Mode::BlackHole,Mode::Kanagawa,Mode::Starry,Mode::Sunrise}){
        size_t counts[4]={};
        for(int level:{0,1,2,3,0}){
            s.density(mode,level);
            auto &field=s.draw(1920,10,mode);
            if(counts[level])assert(field.size()==counts[level]);
            assert(!field.empty() && (!level||field.size()>counts[level-1]));
            counts[level]=field.size();
            if(mode==Mode::Starry){
                ninth::Layout layout(s.rows(mode));
                assert(field.size()==layout.count());
                std::vector<Glyph> dst(layout.count()+ninth::windowExtra);
                ninth::Layer layer;
                layer.compose(dst.data(),field,ninth::sample(30),layout);
                for(size_t k=0;k<std::size(inscriptionData::sites);k++){
                    auto site=inscriptionData::sites[k];auto text=inscriptionData::story[k];
                    size_t start=layout.row(site.row)*layout.width+layout.column(site.col);
                    for(size_t n=0;n<strlen(text);n++)assert(dst[start+n].position.w==text[n]-32);
                }
                for(double t:{0.,2.,10.,25.,36.,43.})layer.compose(dst.data(),field,ninth::sample(t),layout);
            }
        }
        printf("mode %d: %zu %zu %zu %zu cells\n",int(mode),counts[0],counts[1],counts[2],counts[3]);
    }
}
