#import "Renderer.h"
#include <cassert>
#include <cstdio>
#include <vector>
int main(){ @autoreleasepool {
    auto device=MTLCreateSystemDefaultDevice();
    auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:1280 height:720 mipmapped:NO];
    d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModeShared;
    auto target=[device newTextureWithDescriptor:d];
    auto make=[&](){return [[Renderer alloc] initWithDevice:device shader:@"Source/Ink.metal"];};
    auto a=make(),b=make();
    auto render=[&](Renderer *r,ink::Frame frame){
        r.inkFrame=frame;
        assert([r renderTo:target drawable:nil time:frame.pen mode:Mode::Inkwell brightness:1]);
    };
    auto read=[&](){
        std::vector<uint32_t> pixels(1280*720);
        [target getBytes:pixels.data() bytesPerRow:5120 fromRegion:MTLRegionMake2D(0,0,1280,720) mipmapLevel:0];
        return pixels;
    };
    for(int width:{576,720,864,1008}){
        a.inkColumns=b.inkColumns=width;
        // Only the lower-left inscription changes. Switching while held
        // must restore the same pixels, even after a density change.
        assert(!a.hideInkButterfly);
        b.hideInkButterfly=YES;
        ink::Frame page{75,0,12,0};
        render(a,page);auto before=read();render(b,page);assert(before==read());
        page.pen=84;
        render(a,page);auto complete=read();render(b,page);auto plain=read();
        int marks=0;
        for(int y=0;y<720;y++)for(int x=0;x<1280;x++){
            auto k=y*1280+x;
            if(complete[k]==plain[k])continue;
            assert(x>130 && x<275 && y>515 && y<650);
            marks++;
        }
        assert(marks>200);
        a.hideInkButterfly=YES;render(a,page);assert(plain==read());
        a.hideInkButterfly=NO;render(a,page);assert(complete==read());
        for(float pen:{78.f,84.f}){
            ink::Frame locked{pen,.1f,12,12};
            render(a,locked);auto visible=read();render(b,locked);assert(visible!=read());
            locked.wash=1;
            render(a,locked);auto washed=read();render(b,locked);assert(washed==read());
        }
        b.hideInkButterfly=NO;
        for(int i=0;i<=100;i++)@autoreleasepool{
            auto f=ink::rehearsal(.75+i/24.,41.);
            render(a,f);
            if(i==40||i==90){
                auto pixels=read();
                render(b,f);assert(pixels==read());
                if(i==40){
                    auto other=f; other.origin+=7; render(b,other);
                    auto drifted=read();
                    int diff=0;
                    for(size_t k=0;k<pixels.size();k++)diff+=pixels[k]!=drifted[k];
                    assert(diff>200);
                    printf("%d columns, changed initial current affects %d pixels\n",width,diff);
                }
            }
        }
        auto restart=ink::rehearsal(5.2,41.);
        assert(restart.pen>0 && restart.pen<.65 && restart.wash==0);
        render(a,restart);auto clean=read(); render(b,restart);assert(clean==read());
    }
    puts("On-screen sequence matches fresh renderer; restart leaves no old ink.");
}}
