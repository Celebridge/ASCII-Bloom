#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace aquarium {
namespace reef_bake {
struct Span {
    int first,last;
};

inline std::vector<Span> footprints(int cells,int bins){
    std::vector<Span> spans(cells);
    for(int i=0;i<cells;i++){
        const auto begin=std::int64_t(i)*bins;
        spans[i]={int(begin/cells),int((begin+bins-1)/cells)};
    }
    return spans;
}

inline double thickness(unsigned material,double front){
    const double near=std::clamp((front+.64)/1.05,0.,1.);
    switch(material){
        case 1:return .14+.07*near;   // Limestone behind the visible face.
        case 2:return .015+.018*near; // Branch tips and thin fans.
        case 3:return .012;           // Sand at the visible floor.
        case 4:return .07+.045*near;  // Coral heads.
        default:return 0.;
    }
}

constexpr int unreachable=std::numeric_limits<int>::max()/4;
constexpr int maxAxis=std::max({ReefSpace::nx,ReefSpace::ny,ReefSpace::nz});

// The lower envelope of q -> prior[p] + (q - p)^2 gives the exact
// squared distance for one axis. Keep each contributing value before
// updating the line in place. Lines without a seed stay unreachable.
inline void distanceLine(int *line,int stride,int length){
    std::array<int,maxAxis> seed,prior;
    std::array<double,maxAxis> start;
    int count=0;
    for(int p=0;p<length;p++){
        int value=line[p*stride];
        if(value==unreachable)continue;
        double crosses=0.;
        while(count){
            int q=seed[count-1];
            crosses=double(value+p*p-prior[count-1]-q*q)/(2*(p-q));
            if(crosses>start[count-1])break;
            --count;
        }
        seed[count]=p;
        prior[count]=value;
        start[count]=count?crosses:-std::numeric_limits<double>::infinity();
        ++count;
    }
    if(!count)return;
    for(int p=0,best=0;p<length;p++){
        while(best+1<count && start[best+1]<=p)++best;
        int offset=p-seed[best];
        line[p*stride]=prior[best]+offset*offset;
    }
}

inline void distances(std::vector<int>& cells){
    using Space=ReefSpace;
    for(int z=0;z<Space::nz;z++)for(int y=0;y<Space::ny;y++)
        distanceLine(cells.data()+Space::index(0,y,z),1,Space::nx);
    for(int z=0;z<Space::nz;z++)for(int x=0;x<Space::nx;x++)
        distanceLine(cells.data()+Space::index(x,0,z),Space::nx,Space::ny);
    for(int y=0;y<Space::ny;y++)for(int x=0;x<Space::nx;x++)
        distanceLine(cells.data()+Space::index(x,y,0),Space::nx*Space::ny,Space::nz);
}
}

inline bool bakeReefSpace(ReefSpace& dest,const Site* field,int width,int height,int layout){
    using Space=ReefSpace;
    using namespace reef_bake;
    if(!field || width<=0 || height<=0 || !reefRun(layout))return false;
    dest.sway=Space::frondReach(layout);
    const auto columns=footprints(width,Space::nx),rows=footprints(height,Space::ny);
    std::vector<uint8_t> solid(Space::n);
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        const Site& site=field[std::size_t(y)*width+x];
        if(!site.tag)continue;
        if(site.tag>4)return false;
        const double front=.01*site.depth,rear=front-thickness(site.tag,front);
        const int first=std::max(0,int(std::floor((rear-Space::back)*Space::scale)));
        const int last=std::min(Space::nz-1,int(std::ceil((front-Space::back)*Space::scale))-1);
        // Rasterize each visible cell independently. A coarse column may
        // contain several disjoint slabs at different depths.
        for(int z=first;z<=last;z++)for(int iy=rows[y].first;iy<=rows[y].last;iy++)
            for(int ix=columns[x].first;ix<=columns[x].last;ix++)solid[Space::index(ix,iy,z)]=1;
    }

    // X, Y and Z all have a physical stride of one screen height / 72.
    // The half-cell correction places a flat surface between centers.
    std::vector<int> squared(Space::n);
    for(bool inside:{false,true}){
        for(int i=0;i<Space::n;i++)squared[i]=solid[i]!=inside?0:unreachable;
        distances(squared);
        for(int i=0;i<Space::n;i++)if(solid[i]==inside){
            const int value=std::min(127,int(std::lround(4*(std::sqrt(squared[i])-.5))));
            dest.distance[i]=int8_t(inside?-value:value);
        }
    }
    return true;
}
}
