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
// Quick tour with a single renderer. Inspect live allocations separately
// from the process footprint, which also includes recyclable allocator pages.
static int tour(id<MTLDevice> gpu,id<MTLTexture> target){
    Renderer *r=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
    if(!r)return 4;
    for(int scene:{2,3,4,5,6,7,8,9,10,11,12,13,7,2}){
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
int main(int argc,char **argv){
    @autoreleasepool {
        int w=argc>1?atoi(argv[1]):5120,n=argc>2?atoi(argv[2]):240;
        int first=argc>3?atoi(argv[3]):2,last=argc>4?atoi(argv[4]):int(Mode::Haoliang);
        if(n<12 || n>5000 || w<320 || w>7680 || first<2 || last>int(Mode::Haoliang) || first>last)return 1;
        bool paced=getenv("BLOOM_PACED");
        auto gpu=MTLCreateSystemDefaultDevice();
        if(!gpu)return 2;
        auto spec=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:w*9/16 mipmapped:NO];
        spec.storageMode=MTLStorageModePrivate;
        spec.usage=MTLTextureUsageRenderTarget;
        auto target=[gpu newTextureWithDescriptor:spec];
        if(!target)return 3;
        if(getenv("BLOOM_TOUR"))return tour(gpu,target);
        printf("%s  %dx%d  n=%d  %s  milliseconds/frame\n",gpu.name.UTF8String,w,w*9/16,n,paced?"paced":"unpaced");
        for(auto item:catalog) @autoreleasepool {
            auto mode=item.mode;
            if(int(mode)<first || int(mode)>last)continue;
            Renderer *r=[[Renderer alloc] initWithDevice:gpu shader:@"Source/Ink.metal"];
            int level=getenv("BLOOM_DENSITY")?atoi(getenv("BLOOM_DENSITY")):Density{}.get(mode);
            [r setDensity:level forMode:mode];
            if(getenv("BLOOM_DRAGON"))r.dragonPanel=atoi(getenv("BLOOM_DRAGON"));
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
