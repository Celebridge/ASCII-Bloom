// Deterministic observations of the same rays and character cells used on
// the desktop. Does not require a window, permission or a session switch.
#include "Aquarium/Playback.hpp"
#include <cassert>
#include <compression.h>
#include <cstdio>
#include <fstream>
#include <vector>
using namespace aquarium;

static void readGrid(const char* path,void* target,size_t bytes){
    std::ifstream source(path,std::ios::binary);
    assert(source);
    std::vector<uint8_t> v{std::istreambuf_iterator<char>(source),{}};
    assert(compression_decode_buffer((uint8_t*)target,bytes,v.data(),v.size(),nullptr,COMPRESSION_LZFSE)==bytes);
}
static void optics(){
    const RiverLight::Dir d={.6,.8,0};
    const auto flat=RiverLight::bend(d,0,0),ripple=RiverLight::bend(d,.09,-.06);
    assert(abs(flat.x-.6/1.333)<1e-9 && flat.y>d.y);
    assert(abs(ripple.z)>.01 && abs(ripple.x-flat.x)>.01);
    for(auto ray:{ripple,flat})assert(abs(sq(ray.x)+sq(ray.y)+sq(ray.z)-1)<1e-8);
    auto r=std::make_unique<RiverLight>();
    double left=0,right=0,change=0;
    std::vector<float> previous;
    for(double t:{0.,.15,.29,1.5,4.7,12.2}){
        r->trace(t);
        for(int j=0;j<=r->nz;j++)for(int i=0;i<=r->nx;i++) {
            const auto& s=r->tile[r->index(i,j)];
            assert(std::isfinite(s.height)&&abs(s.height)<.04);
            if(i<r->nx/4)left+=sq(s.height);
            if(i>r->nx*3/4)right+=sq(s.height);
        }
        std::vector<float> v;
        for(const auto* f:{&r->glass,&r->floor,&r->shafts}){
            double sum=0;
            for(int j=0;j<r->rows;j++){
                RiverLight::Field::Scanline line;
                const double y=(j+.5)/r->rows;
                f->row(line,y);
                for(int i=0;i<r->cols;i++){
                    const double x=(i+.5)/r->cols;
                    float a=line.at(x*(r->cols-1));
                    assert(std::isfinite(a)&&a>=0&&abs(f->at(x,y)-a)<.00001);
                    sum+=a;v.push_back(a);
                }
            }
            assert(sum>1.);
        }
        if(!previous.empty())for(size_t i=0;i<v.size();i++)change+=abs(v[i]-previous[i]);
        previous=std::move(v);
    }
    assert(right>left*1.1 && change>1.);
}
static void edge(int w){
    auto r=painter(Mode::Haoliang,w);
    auto route=std::make_unique<Route>();
    readGrid("build/Aquariums/route-4.lzfse",route.get(),sizeof(*route));
    char file[128];std::snprintf(file,sizeof(file),"build/Aquariums/grid-6-%d.lzfse",w);
    size_t bytes=0;auto grid=r->river(bytes);readGrid(file,grid,bytes);
    assert(r->scenery(nullptr,route.get()));
    double peak=0;
    for(double t:{.5,1.4,4.,11.,19.,35.73,48.91,720.001,8357.367}){
        auto f=r->draw(t,{}, {},{});
        assert(f.cells && f.columns==w);
        double previous=-1;
        for(int j=int(round(.133*f.rows))-1;j<=int(round(.20*f.rows));j++){
            int water=0,lines=0;
            for(int i=w/8;i<w*7/8;i++){
                auto c=f.cells+4*(j*w+i);
                if(c[3])continue;
                water++;
                if(c[0]==code('-')||c[0]==code('~')||c[0]==code('='))lines++;
            }
            assert(water>w/4);
            double share=double(lines)/water;
            if(previous>=0)peak=max(peak,abs(share-previous));
            previous=share;
        }
    }
    // A full-width roof cutoff in build 27 produced jumps above 0.40.
    printf("Haoliang %d columns, peak change in horizontal marks %.4f\n",w,peak);
    assert(peak<.19);
}
int main(){optics(); for(int w:{432,576,720,864})edge(w);}
