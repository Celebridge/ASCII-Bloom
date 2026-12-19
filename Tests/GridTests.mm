// A few off-screen comparisons. No display capture or wallpaper installation.
#import "Renderer.h"
#include <algorithm>
#include <cstdio>
#include <vector>

static bool compare(Renderer *r,id<MTLDevice> gpu,int width,int height,Mode mode,double t,float brightness,bool fast){
    auto spec=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:width height:height mipmapped:NO];
    spec.storageMode=MTLStorageModeShared;
    spec.usage=MTLTextureUsageRenderTarget;
    auto texture=[gpu newTextureWithDescriptor:spec];
    if(!texture)return false;
    r.visitor=ninth::sample(t);
    r.morning=harbour::rehearsal(t);
    float stamp=mode==Mode::Starry?r.visitor.sky:t;
    r.forceRectangles=YES;
    if(![r renderTo:texture drawable:nil time:stamp mode:mode brightness:brightness] || r.usedGrid)return false;
    std::vector<unsigned char> base(width*height*4);
    [texture getBytes:base.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
    [NSThread sleepForTimeInterval:.05];
    r.forceRectangles=NO;
    if(![r renderTo:texture drawable:nil time:stamp mode:mode brightness:brightness] || r.usedGrid!=fast)return false;
    int maxDelta=0;
    long long sum=0,large=0;
    std::vector<unsigned char> strip(width*4*64);
    for(int y=0;y<height;y+=64){
        int h=std::min(64,height-y);
        [texture getBytes:strip.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,y,width,h) mipmapLevel:0];
        for(int j=0;j<width*h*4;j++){
            int delta=std::abs(int(base[y*width*4+j])-int(strip[j]));
            if(j%4==3){if(delta)return false;continue;}
            sum+=delta;
            maxDelta=std::max(maxDelta,delta);
            large+=delta>3;
        }
    }
    printf("%dx%d %s mode=%d t=%.2f max=%d mean=%.5f over3=%lld\n",width,height,
           fast?"grid":"fallback",int(mode),t,maxDelta,double(sum)/(width*height*3),large);
    return fast?(maxDelta<=3 && sum<width*height*.6):maxDelta==0;
}
int main(){
    @autoreleasepool{
        auto gpu=MTLCreateSystemDefaultDevice();
        Renderer *r=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
        if(!r)return 2;
        bool good=true;
        for(int w:{576,960,1280,1920,2560,3840,5120}){
            for(auto mode:{Mode::Starry,Mode::Sunrise,Mode::Kanagawa}) @autoreleasepool{
                double t=w==960?.5:(w==1920?36.5:w==2560?10.:w==3840?13.:31.);
                if(mode==Mode::Sunrise)t=w==3840?3.8:10;
                good&=compare(r,gpu,w,w*9/16,mode,t,(w==3840||mode==Mode::Starry)?1.32f:1.f,true);
                [NSThread sleepForTimeInterval:.12];
            }
        }
        for(auto mode:{Mode::Starry,Mode::Sunrise,Mode::Kanagawa,Mode::BlackHole}) @autoreleasepool{
            good&=compare(r,gpu,960,isPainting(mode)?600:540,mode,10.,1.f,false);
        }
        for(auto mode:{Mode::Starry,Mode::Kanagawa,Mode::Sunrise})for(int level:{0,2,3}){
            [r setDensity:level forMode:mode];
            good&=compare(r,gpu,1920,1080,mode,12.,1.f,true);
        }
        return good?0:1;
    }
}
