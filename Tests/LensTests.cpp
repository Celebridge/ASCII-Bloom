#include "Scene.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
int main(){
    lens::Flight f;
    assert(!f.frame(100).light && f.frame(428).light==1);
    for(double t:{1.,13.,15.,19.,37.}){
        auto p=lens::rehearsal(t),q=lens::rehearsal(t+.00001);
        assert(std::abs(p.light-q.light)<.001 && std::abs(p.turn-q.turn)<.001);
    }
    assert(lens::rehearsal(14).light<.25 && lens::rehearsal(16.5).light>.99);
    assert(lens::rehearsal(19).turn==.5 && !lens::rehearsal(38).light);
    f.present(true,100);
    auto mid=f.frame(103);
    f.present(false,103);
    assert(f.frame(103).turn==mid.turn && f.frame(103).light==mid.light);
    assert(!f.frame(145).light);
    Scene s;
    for(float seconds:{1.6f,2.8f,5.f,31.f,33.f}){
        auto before=s.draw(1920,seconds,Mode::BlackHole);
        Atmosphere a;
        a.trip=lens::orbit(seconds);
        auto &after=s.draw(1920,seconds,Mode::BlackHole,a);
        int changes=0;
        for(size_t i=0;i<before.size();++i){
            assert(after[i].ink.x>=before[i].ink.x);
            changes+=after[i].position.w!=before[i].position.w;
        }
        assert(changes>0 && changes<160);
    }
    for(float width:{1920.f,1080.f,607.5f}){
        auto base=s.draw(width,18,Mode::BlackHole);
        Atmosphere look;
        look.trip=lens::orbit(18);
        auto &image=s.draw(width,18,Mode::BlackHole,look);
        int upper=0,lower=0;
        for(size_t n=0;n<image.size();n++){
            assert(image[n].position.z==base[0].position.z);
            if(n<base.size() && image[n].position.w==base[n].position.w)continue;
            auto g=image[n];
            assert(g.position.w>=0 && g.position.w<95);
            assert(g.ink.x==g.ink.y && g.ink.y==g.ink.z);
            // Away from the inscription, even the spaces between wings
            // must never darken an existing filament.
            if(n<base.size() && (g.position.y<460 || g.position.y>600))
                assert(g.ink.x>=base[n].ink.x);
            if(g.position.y<460)upper++;
            if(g.position.y>600)lower++;
        }
        assert(upper>12 && lower>9);
        std::string text;
        for(size_t i=0;i<base.size();i++){
            for(int k=0;k<3;k++)assert(image[i].position[k]==base[i].position[k]);
            text+=char(image[i].position.w+32);
        }
        if(width==1920)assert(text.find("Even light must bend to see you twice.")!=std::string::npos);
        auto &plain=s.draw(width,18,Mode::BlackHole);
        assert(plain.size()==base.size() && !memcmp(plain.data(),base.data(),base.size()*sizeof(Glyph)));
        printf("Lens %.1f: %d primary and %d secondary marks, clean return\n",width,upper,lower);
    }
}
