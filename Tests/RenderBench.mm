// Measure render cost, not compositor, whole-device utilisation or energy.
// The clock advances at 24 fps even in an unpaced run.
#import "Renderer.h"
#include "Catalog.hpp"
#include "Density.hpp"
#include <algorithm>
#include <mach/mach.h>
#include <malloc/malloc.h>
#include <cstdio>
#include <ctime>
#include <vector>
#include <unistd.h>

static double percentile(std::vector<double> v,double p){
    std::sort(v.begin(),v.end());
    return v[size_t((v.size()-1)*p)];
}
static double cpuTime(){
    return double(clock_gettime_nsec_np(CLOCK_PROCESS_CPUTIME_ID))*1e-9;
}
// Paired offscreen replay of overlapping 2x windows. Both runs show
// the same 576-column lagoon. The old cadence also rendered the exposed
// portion of the controls window (a complete 720-column Haoliang pass).
static int previewPair(id<MTLDevice> gpu,int frames){
    auto surface=[&](int w,int h){
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
            width:w height:h mipmapped:NO];
        d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModePrivate;
        return [gpu newTextureWithDescriptor:d];
    };
    auto front=surface(1306,734),back=surface(1408,496);
    Renderer *studio=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
    Renderer *controls=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
    if(!front||!back||!studio||!controls)return 2;
    [controls setDensity:2 forMode:Mode::Haoliang];
    [studio setDensity:1 forMode:Mode::Studio];
    studio.studioPlan=aquarium::recommended(7);
    for(bool both:{true,false,false,true}){
        double cpu=0,metal=0;
        for(int i=-24;i<frames;i++) @autoreleasepool {
            const double t=1.5+i/24.;
            auto start=cpuTime();
            if(both){
                controls.aquariumTime=t;
                if(![controls renderTo:back drawable:nil time:t mode:Mode::Haoliang brightness:1])return 4;
            }
            studio.aquariumTime=t;
            if(![studio renderTo:front drawable:nil time:t mode:Mode::Studio brightness:1])return 4;
            if(i>=0){
                cpu+=cpuTime()-start;
                metal+=studio.lastGPUTime+(both?controls.lastGPUTime:0.);
            }
        }
        printf("editor %s  n=%d  CPU %.3f ms  GPU %.3f ms per tick\n",
               both?"plus controls":"alone",frames,1000*cpu/frames,1000*metal/frames);
    }
    return 0;
}
// Quick tour with a single renderer. Inspect live allocations separately
// from the process footprint, which also includes recyclable allocator pages.
static int tour(id<MTLDevice> gpu,id<MTLTexture> target){
    Renderer *r=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
    if(!r)return 4;
    for(int scene:{2,3,4,5,6,7,8,9,10,11,12,13,14,16,7,2}){
        auto item=catalog[scene-2];auto mode=item.mode;
        [r setDensity:Density{}.get(mode) forMode:mode];
        int n=scene==2?384:scene==3?389:12;
        double start=CACurrentMediaTime(),first=0;
        for(int j=0;j<n;j++) @autoreleasepool{
            float t=j/24.f;
            if(mode==Mode::Inkwell)r.inkFrame=ink::Frame{t,0,t,0};
            if(![r renderTo:target drawable:nil time:t mode:mode brightness:1])return 4;
            if(!j)first=CACurrentMediaTime()-start;
        }
        usleep(80000);
        malloc_statistics_t heap{};
        malloc_zone_statistics(nullptr,&heap);
        task_vm_info_data_t stats{};
        mach_msg_type_number_t count=TASK_VM_INFO_COUNT;
        if(task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&stats,&count)!=KERN_SUCCESS)return 5;
        printf("%s  live heap %.1f MiB  footprint %.1f MiB  Metal %.1f MiB  first %.2f ms\n",item.id,
               heap.size_in_use/1048576.,stats.phys_footprint/1048576.,gpu.currentAllocatedSize/1048576.,first*1000);
        fflush(stdout);
    }
    return 0;
}
// On the same target, play the same section of each aquarium at each
// grid density. Exclude loading and report time through GPU completion.
static int aquariumSurvey(id<MTLDevice> gpu,id<MTLTexture> target,int n,bool paced,int first,int last){
    printf("mode,habitat,columns,frames,cpuMean,gpuMedian,gpu95,wallMedian,wall95,wallMax,over24\n");
    const int only=getenv("BLOOM_HABITAT")?atoi(getenv("BLOOM_HABITAT")):-1;
    const int specific=getenv("BLOOM_DENSITY")?atoi(getenv("BLOOM_DENSITY")):-1;
    if(only>=aquarium::habitatCount || specific>=Density::aquariumLevels)return 2;
    for(int m=std::max(first,int(Mode::Amber));m<=last;++m){
        const Mode mode=Mode(m);
        int sets=mode==Mode::Studio?aquarium::habitatCount:1;
        for(int i=0;i<sets;++i)@autoreleasepool{
            if(mode==Mode::Studio&&only>=0&&i!=only)continue;
            auto r=[[Renderer alloc]initWithDevice:gpu shader:@"Source/Ink.metal"];
            if(!r)return 3;
            if(mode==Mode::Studio){
                auto p=aquarium::recommended(i);
                if(const char* wire=getenv("BLOOM_STOCK")){
                    if(only!=i||!aquarium::decode(wire,p)||p.habitat!=i)return 2;
                }
                r.studioPlan=p;
            }
            bool interactive=getenv("BLOOM_POINTER")!=nullptr;
            AquaOptions options;options.pointer=interactive;r.aquarium=options;
            // Reverse alternate rows so the highest level doesn't always
            // follow a warmer run. Force a particular level for repeats.
            for(int pass=0;pass<(specific<0?4:1);pass++){
                int level=specific<0?((m+i)%2?5-pass:2+pass):specific;
                [r setDensity:level forMode:mode];
                std::vector<double> times,wall;
                double cost=0,until=0;
                int late=0;
                for(int j=-16;j<n;j++)@autoreleasepool{
                    double t=4.67+j/24.;
                    if(interactive)[r aquariumPointer:CGPointMake(.5+.28*cos(2.8*t),.41+.13*sin(4.4*t)) speed:.59];
                    r.aquariumTime=t;
                    double cpu=cpuTime(),begin=CACurrentMediaTime();
                    if(![r renderTo:target drawable:nil time:float(t) mode:mode brightness:1])return 4;
                    const double duration=CACurrentMediaTime()-begin;
                    if(j>=0){
                        cost+=cpuTime()-cpu;
                        late+=duration>1./24;
                        wall.push_back(duration*1000);
                        if(!(r.lastGPUTime>0))return 5;
                        times.push_back(r.lastGPUTime*1000);
                    }
                    if(paced){
                        until=std::max(until+1./24,begin+1./24-.00025);
                        double wait=until-CACurrentMediaTime();
                        if(wait>0)usleep(unsigned(wait*1e6));
                    }
                }
                printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d\n",m,
                       mode==Mode::Studio?i:-1,Density::aquariumColumns(level),n,cost*1e3/n,
                       percentile(times,.5),percentile(times,.95),percentile(wall,.5),
                       percentile(wall,.95),percentile(wall,1.),late);
                fflush(stdout);
            }
        }
    }
    return 0;
}

int main(int argc,char **argv){
    @autoreleasepool {
        int w=argc>1?atoi(argv[1]):5120,n=argc>2?atoi(argv[2]):240;
        int first=argc>3?atoi(argv[3]):2,last=argc>4?atoi(argv[4]):int(lastMode);
        if(n<12 || n>5000 || w<320 || w>7680 || first<2 || last>int(lastMode) || first>last)return 1;
        bool paced=getenv("BLOOM_PACED");
        auto gpu=MTLCreateSystemDefaultDevice();
        if(!gpu)return 2;
        auto spec=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:w*9/16 mipmapped:NO];
        spec.storageMode=MTLStorageModePrivate;
        spec.usage=MTLTextureUsageRenderTarget;
        auto target=[gpu newTextureWithDescriptor:spec];
        if(!target)return 3;
        if(getenv("BLOOM_SURVEY"))return aquariumSurvey(gpu,target,n,paced,first,last);
        if(getenv("BLOOM_TOUR"))return tour(gpu,target);
        if(getenv("BLOOM_PREVIEW_PAIR"))return previewPair(gpu,n);
        printf("%s  %dx%d  n=%d  %s  milliseconds/frame\n",gpu.name.UTF8String,w,w*9/16,n,paced?"paced":"unpaced");
        for(auto item:catalog) @autoreleasepool {
            auto mode=item.mode;
            if(!inLibrary(mode)||int(mode)<first || int(mode)>last)continue;
            Renderer *r=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
            int level=getenv("BLOOM_DENSITY")?atoi(getenv("BLOOM_DENSITY")):Density{}.get(mode);
            [r setDensity:level forMode:mode];
            if(getenv("BLOOM_DRAGON"))r.dragonPanel=atoi(getenv("BLOOM_DRAGON"));
            if(mode==Mode::Studio && getenv("BLOOM_HABITAT")){
                int h=atoi(getenv("BLOOM_HABITAT"));
                if(h<0||h>=aquarium::habitatCount)return 2;
                r.studioPlan=aquarium::recommended(h);
            }
            std::vector<double> times;
            double cost=0,wall=0;
            double epoch=CACurrentMediaTime();
            for(int j=-24;j<n;j++) @autoreleasepool {
                double now=(j+24)/24.;
                double t=item.period>0?fmod(now,item.period):now;
                if(mode==Mode::BlackHole)t=round(t*orbitTicksPerSecond)/orbitTicksPerSecond;
                if(mode==Mode::Inkwell){
                    t=getenv("BLOOM_WRITING")?t:ink::settled;
                    r.inkFrame=ink::Frame{float(t),0,float(now),0};
                }
                double start=cpuTime(),begin=CACurrentMediaTime();
                if(![r renderTo:target drawable:nil time:t mode:mode brightness:1])return 4;
                if(j>=0){
                    cost+=cpuTime()-start;wall+=CACurrentMediaTime()-begin;
                    double elapsed=r.lastGPUTime*1e3;
                    if(!(elapsed>0))return 5;
                    times.push_back(elapsed);
                }
                if(paced){
                    double delay=epoch+(j+25)/24.-CACurrentMediaTime();
                    if(delay>0)usleep(unsigned(delay*1e6));
                }
            }
            printf("%s  density %d  GPU p50 %.4f  p95 %.4f  CPU mean %.4f  wall mean %.4f\n",
                   item.id,level,percentile(times,.5),percentile(times,.95),cost*1000/n,wall*1000/n);
            fflush(stdout);
        }
    }
}
