#include "TrainAtlas.hpp"
// Exercise the same two passes as the app, without a desktop or a window.
#import "Renderer.h"
#import "NightMoments.h"
#include "Catalog.hpp"
#include "Density.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <bitset>
#include <vector>

template<class T> static std::vector<T> readGrid(id<MTLTexture> t){
    assert(t);
    std::vector<T> data(t.width*t.height);
    [t getBytes:data.data() bytesPerRow:sizeof(T)*t.width fromRegion:MTLRegionMake2D(0,0,t.width,t.height) mipmapLevel:0];
    return data;
}
using Frame=std::vector<uint32_t>;
static double distance(const Frame &a,const Frame &b){
    assert(a.size()==b.size());
    double total=0;
    for(size_t i=0;i<a.size();i++){
        assert((a[i]>>24)==255 && (b[i]>>24)==255);
        for(int k:{0,8,16})total+=abs(int((a[i]>>k)&255)-int((b[i]>>k)&255));
    }
    return total/(a.size()*3.);
}
static double mean(const Frame &pixels){
    double total=0;
    for(auto p:pixels)total+=(p>>8)&255;
    return total/pixels.size();
}
// Measure the visible result, not raw material colours. Use medians over
// patches so changes in Menlo hinting do not move an isolated pixel test.
static double tone(const Frame &pixels,double x,double y,double w,double h){
    assert(pixels.size()==1024*576);
    std::vector<int> sample;
    for(int j=int(y*576);j<int((y+h)*576);j++)for(int i=int(x*1024);i<int((x+w)*1024);i++){
        uint32_t c=pixels[j*1024+i];
        sample.push_back((54*((c>>16)&255)+183*((c>>8)&255)+19*(c&255)+128)>>8);
    }
    auto mid=sample.begin()+sample.size()/2;
    std::nth_element(sample.begin(),mid,sample.end());
    return *mid;
}
static void checkTrain(const Frame &town,const Frame &water,const Frame &tunnel,const Frame &passing){
    for(const Frame *frame:{&town,&water}){
        // Sample the open glass only. The woven curtain, headrest and
        // sill must not be able to mask a dim exterior.
        double outside=tone(*frame,.05,.115,.72,.625);
        assert(outside>45 && outside<88);
        assert(tone(*frame,.06,.44,.70,.085)>40 && tone(*frame,.06,.65,.68,.125)>25);
        assert(tone(*frame,.303,.12,.012,.015)>172);
        // The left edge opens directly on sky, while the seat and the
        // receding sunlit sill occupy the right and lower-right margins.
        assert(tone(*frame,0,.19,.025,.13)>25);
        assert(tone(*frame,.937,.475,.045,.05)>128);
        assert(tone(*frame,.935,.824,.045,.08)<86);
    }
    assert(tone(tunnel,.05,.115,.72,.625)<23);
    // The light brushes the seat as the other train passes. The cloth
    // must remain brighter than the upholstery in both environments.
    for(const Frame *frame:{&town,&tunnel,&passing}){
        double fabric=tone(*frame,.917,.812,.046,.064);
        double cotton=tone(*frame,.947,.500,.04,.08);
        assert(cotton>fabric+70);
        assert(tone(*frame,.982,.138,.016,.033)>169);
    }
    // Follow three bays at the same moment, now in perspective. Sample
    // the upper and lower halves of each pane clear of its jambs.
    for(int bay:{14,15,16}){
        double ratio=((bay+.5)*1.56-19.5-14*.15)/3.39;
        double sn=.5785909,cs=.815618;
        double ray=(ratio*cs-sn)/(cs+ratio*sn);
        double x=.5+ray/(1.34*16/9)-.006;
        double vertical=(cs-sn*ray)/(1.34*1.56*1.59);
        double upper=tone(passing,x,.413-.17*vertical-.006,.012,.012);
        double lower=tone(passing,x,.413+.13*vertical-.006,.012,.012);
        assert(lower>58 && lower>upper*.67);
    }
}
int main(){
    @autoreleasepool {
        auto gpu=MTLCreateSystemDefaultDevice();
        auto r=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
        assert(r);
        auto make=[&](int w,int h){
            auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                width:w height:h mipmapped:NO];
            d.storageMode=MTLStorageModeShared;
            d.usage=MTLTextureUsageRenderTarget;
            return [gpu newTextureWithDescriptor:d];
        };
        id<MTLTexture> canvas=make(1024,576);
        auto capture=[&](Mode mode,float t,float power=1.f){
            @autoreleasepool {
                assert([r renderTo:canvas drawable:nil time:t mode:mode brightness:power]);
                return readGrid<uint32_t>(canvas);
            }
        };
        for(const auto &entry:catalog)if(inLibrary(entry.mode) && isNocturne(entry.mode)) @autoreleasepool {
            const Mode m=entry.mode;
            const float period=entry.period;
            for(int level=0;level<Density::levels;level++) @autoreleasepool {
                [r setDensity:level forMode:m];
                auto start=capture(m,0);
                auto material=[r testCabinMaterial];
                assert((material!=nil)==(m==Mode::Train));
                if(material)assert(material.width==trainAtlas::width && material.height==trainAtlas::height &&
                                    material.mipmapLevelCount==4 && material.pixelFormat==MTLPixelFormatRGBA8Unorm);
                auto cells=[r testNightCells];
                int w=576+level*144;
                assert(int(cells.width)==w && cells.height==NSUInteger(round(w*.35)));
                auto original=readGrid<uint64_t>(cells);
                std::bitset<95> codes;
                for(auto pair:original){
                    int idx=(pair>>24)&255;
                    assert(idx<95 && pair>>56==0);
                    codes.set(idx);
                }
                assert(codes.count()>=6 && mean(start)>1.);
                if(m==Mode::Train)checkTrain(start,capture(m,9),capture(m,36.52f),capture(m,56.15f));
                assert(start==capture(m,period));
                assert(original==readGrid<uint64_t>([r testNightCells]));
                assert(capture(m,-.5f)==capture(m,period-.5f));
                auto a=capture(m,period-1.f/24),b=capture(m,1.f/24);
                double seam=distance(a,start),step=distance(b,start);
                assert(step>.001 && seam<step*3+.3);
                assert(mean(capture(m,0,.55f))<mean(start)*.65);
                r.atmosphere=Atmosphere{.48f,1.f,0,0};
                auto lock=capture(m,0);
                assert(mean(lock)<mean(start));
                r.atmosphere={};
                Frame previous;
                for(const auto &moment:nightMoments[nightIndex(m)]){
                    auto current=capture(m,moment.time);
                    if(!previous.empty())assert(distance(previous,current)>.035);
                    previous=std::move(current);
                }
                assert(start==capture(m,0));
                assert(material==[r testCabinMaterial]);
                printf("%s %dx%lu: %zu glyphs, mean %.2f, seam %.3f vs step %.3f\n",
                       entry.id,w,(unsigned long)cells.height,codes.count(),mean(start),seam,step);
            }
        }
        for(auto size:{std::pair{533,947},std::pair{768,768},std::pair{1599,551},std::pair{1920,540}}){
            canvas=make(size.first,size.second);
            auto crane=capture(Mode::Crane,11);
            auto train=capture(Mode::Train,11);
            for(const auto &entry:catalog)if(inLibrary(entry.mode) && isNocturne(entry.mode)){
                auto frame=capture(entry.mode,2);
                assert(mean(frame)>1 && mean(frame)<160);
                assert([r testNightCells].width==NSUInteger(round(1008.*size.first/size.second*9./16.)));
            }
            capture(Mode::Crane,0);
            assert(![r testNightCells] && ![r testCabinMaterial]);
            assert(capture(Mode::Train,11)==train);
            assert(capture(Mode::Crane,11)==crane && ![r testCabinMaterial]);
        }
        puts("OK: density, glyphs, signed time, loop, pause, brightness, cues, lock, aspect and return");
    }
}
