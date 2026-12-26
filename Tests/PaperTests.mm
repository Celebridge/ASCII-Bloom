// Inspect the cells and final pixels, with no windows or settings changes.
#import "Renderer.h"
#include "Catalog.hpp"
#include "Density.hpp"
#include "Scroll.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <set>
#include <vector>
#include <cstdio>

using Pixels=std::vector<uint32_t>;
static Pixels readPixels(id<MTLTexture> t){
    assert(t);
    Pixels pixels(t.width*t.height);
    [t getBytes:pixels.data() bytesPerRow:t.width*4 fromRegion:MTLRegionMake2D(0,0,t.width,t.height) mipmapLevel:0];
    return pixels;
}
static unsigned changes(const Pixels &a,const Pixels &b){
    assert(a.size()==b.size());
    unsigned changed=0;
    for(size_t i=0;i<a.size();i++)changed+=a[i]!=b[i];
    return changed;
}
static void checkCells(const Pixels &cells){
    std::set<unsigned> codes;
    for(auto site:cells){
        assert((site&255)<=94);
        codes.insert(site&255);
    }
    assert(codes.size()>=6);
}
static double light(const Pixels &pixels){
    double total=0;
    for(auto pixel:pixels){
        assert(pixel>>24==255);
        total+=(pixel>>8)&255;
    }
    return total/pixels.size();
}
int main(){
    @autoreleasepool {
        auto gpu=MTLCreateSystemDefaultDevice();
        assert(gpu);
        Renderer *r=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
        assert(r);
        auto make=[&](int w,int h){
            auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];
            d.storageMode=MTLStorageModeShared;
            d.usage=MTLTextureUsageRenderTarget;
            return [gpu newTextureWithDescriptor:d];
        };
        id<MTLTexture> target=make(960,540);
        auto frame=[&](Mode m,double t,float power=1.f){
            @autoreleasepool {
                assert([r renderTo:target drawable:nil time:t mode:m brightness:power]);
                return readPixels([r testCells]);
            }
        };
        assert(r.dragonPanel==7);
        assert(scroll::select(10)==7 && scroll::select(-1)==7);
        auto original=frame(Mode::Dragons,stillSecond(Mode::Dragons));
        auto photo=readPixels(target);
        for(int value:{0,10,-1}){
            r.dragonPanel=value;
            assert(frame(Mode::Dragons,stillSecond(Mode::Dragons))==original);
        }
        for(int level:{0,1,2,3}){
            unsigned w=576+144*level,h=unsigned(roundf(w*.35f));
            std::vector<Pixels> earlier;
            for(int chapter=1;chapter<=dragonCount+1;chapter++){
                Mode m=chapter>dragonCount?Mode::Crane:Mode::Dragons;
                double period=scenePeriod(m);
                [r setDensity:level forMode:m];r.dragonPanel=chapter;
                auto a=frame(m,0.);
                assert([r testCells].width==w && [r testCells].height==h);
                checkCells(a);
                for(auto &old:earlier)assert(changes(a,old)>a.size()/2);
                earlier.push_back(a);
                assert(a==frame(m,period));
                auto last=frame(m,period-1./24),first=frame(m,1./24);
                unsigned seam=changes(a,last),normal=changes(first,a);
                assert(seam<4*normal+30 && normal<4*seam+30);
                auto still=frame(m,stillSecond(m));
                assert(changes(still,a)>a.size()/(m==Mode::Crane?100:4));
                assert(still==frame(m,stillSecond(m),.55));
                double soft=light(readPixels(target));
                assert(still==frame(m,stillSecond(m),1.32));
                assert(soft>4 && light(readPixels(target))>soft*1.4);
                r.atmosphere=Atmosphere{.48,1,0,0};
                auto locked=frame(m,stillSecond(m));
                assert(locked!=still);
                r.atmosphere=Atmosphere{.48,1,1,.5};
                assert(locked!=frame(m,stillSecond(m)));
                r.atmosphere=Atmosphere{};
                assert(still==frame(m,stillSecond(m)));
            }
            printf("Grid %u x %u: nine distinct views, crane, loop, light and stages OK\n",w,h);
        }
        // Explicitly cross several modes so both the hot and evicted caches
        // are covered. Returning to a work must not change the picture.
        r.dragonPanel=defaultDragon;
        std::array<Pixels,std::size(catalog)> reference;
        for(int pass=0;pass<2;pass++)for(auto item:catalog) @autoreleasepool {
            auto m=item.mode;
            int level=m==Mode::Dragons?1:((int(m)+1)%4);
            if(pass==0)[r setDensity:level forMode:m];
            if(m==Mode::Inkwell)r.inkFrame=ink::Frame{84,0,45,0};
            assert([r renderTo:target drawable:nil time:stillSecond(m) mode:m brightness:1]);
            auto pixels=readPixels(target);
            if(m==Mode::Dragons)assert(pixels==photo && readPixels([r testCells])==original);
            auto &old=reference[int(m)-2];
            if(!pass)old=pixels;
            else assert(old==pixels);
        }
        for(auto w:{303,768,1600,1920,2560}) @autoreleasepool {
            target=make(w,720);
            for(auto mode:{Mode::Dragons,Mode::Crane}){
                [r setDensity:1 forMode:mode];
                auto grid=frame(mode,1.5);
                checkCells(grid);
                assert([r testCells].width==NSUInteger(round(w*720./1280)));
                assert([r testCells].height==252);
                assert(light(readPixels(target))>10);
                assert(grid==frame(mode,1.5+scenePeriod(mode)));
            }
        }
        puts("Cache eviction/revisit, narrow, wide and odd dimensions OK");
    }
}
