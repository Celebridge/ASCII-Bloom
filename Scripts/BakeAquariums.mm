// Build on macOS with system JavaScriptCore. Only the original geometric
// drawing programs are evaluated. The app contains no script interpreter.
#import <Foundation/Foundation.h>
#import <JavaScriptCore/JavaScriptCore.h>
#include <compression.h>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "Aquarium/Plants.hpp"
#include "Aquarium/Track.hpp"
#include "BakeReef.hpp"
#include "ReefHandoff.hpp"
#include "../Assets/Aquarium/Cape/Headland.hpp"
#include "Density.hpp"
using namespace aquarium;

static bool save(NSString *path,const void* raw,size_t size){
    std::vector<uint8_t> bytes(size+4096);
    size_t n=compression_encode_buffer(bytes.data(),bytes.size(),static_cast<const uint8_t*>(raw),
        size,nullptr,COMPRESSION_LZFSE);
    if(!n)return false;
    return [[NSData dataWithBytes:bytes.data() length:n] writeToFile:path atomically:YES];
}
static bool sampleRoute(Route& route,School& school){
    if(school.number<=0||school.number>maxSchool)return false;
    for(int blk=0;blk<blocks;blk++){
        school.time=double(blk*stride)/hz;
        auto &target=route.sample[blk];
        for(int n=0;n<school.number;n++)target.fish[n].save(school.shoal[n]);
        if(blk+1<blocks)for(int frame=0;frame<stride;frame++)school.step(1./hz);
    }
    return route.valid(school.number);
}

static bool bakeCourse(NSString* dir,int habitat,const Site* terrain,int w,int h){
    auto course=std::make_unique<ReefCourse>();
    course->layout=habitat;
    if(!bakeReefSpace(course->obstacles,terrain,w,h,habitat))return false;
    School school{};
    school.habitatID=haoliang;
    school.reef=&course->obstacles;
    school.seedTank();
    // Let the initial school settle outside the new reef before frame zero.
    school.time=-4;
    for(int i=0;i<4*hz;i++)school.step(1./hz);
    if(!sampleRoute(course->path,school))return false;
    fitReefHandoff(*course);
    auto path=[NSString stringWithFormat:@"course-%d.lzfse",habitat];
    return save([dir stringByAppendingPathComponent:path],course.get(),sizeof(*course));
}

int main(int argc,char**argv){@autoreleasepool{
    if(argc!=2)return 2;
    NSString *dir=@(argv[1]);
    JSContext *js=[JSContext new];
    __block bool failed=false;
    js.exceptionHandler=^(JSContext*,JSValue *exception){NSLog(@"%@",exception);failed=true;};
    for(NSString *name in @[@"amber",@"creek",@"garden",@"near",@"iwagumi",@"igarape",@"reefs",@"cape",@"channel",@"bay",@"substrate",@"land",@"haoliang"]){
        NSString *path=[NSString stringWithFormat:@"Assets/Aquarium/%@.js",name];
        NSString *code=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
        if(!code.length)return 3;
        [js evaluateScript:code];
        if(failed)return 4;
    }
    JSValue *make=[js evaluateScript:@"(function(w,h,i){if(i===6)return haoliangTerrain(w,h);const a=new Uint8Array(6*w*h);bakeScenery(w,h,a,i);return a;})"];
    for(int level=0;level<Density::aquariumLevels;++level)for(int id:{0,1,2,3,4,5,6,7,8,9,10,11,20,21})@autoreleasepool{
        int w=Density::aquariumColumns(level),h=rowsFor(w);
        JSValue *result=[make callWithArguments:@[@(w),@(h),@(id)]];
        if(failed||!result)return 5;
        JSContextRef context=js.JSGlobalContextRef;
        JSObjectRef array=JSValueToObject(context,result.JSValueRef,nullptr);
        size_t size=JSObjectGetTypedArrayByteLength(context,array,nullptr);
        if(size!=(id==6?sizeof(Bank)+size_t(w)*h*sizeof(RiverCell):sizeof(Site)*w*h))return 6;
        // A JSC pointer is valid until the next call into the VM.
        auto src=JSObjectGetTypedArrayBytesPtr(context,array,nullptr);
        if(!src)return 7;
        std::vector<uint8_t> copy(size);memcpy(copy.data(),src,size);
        // Grid 10 hosts the outer reef. Layouts 20 and 21 own their grid ids.
        const int sea=id==10?8:id>=20?id:-1;
        if(reefRun(sea)){
            std::vector<Site> field(size/sizeof(Site));
            memcpy(field.data(),copy.data(),size);
            if(sea==20){
                cape::Headland(w,h,field.data()).develop();
                memcpy(copy.data(),field.data(),size);
            }
            if(level==Density::aquariumLevels-1 && !bakeCourse(dir,sea,field.data(),w,h))return 13;
        }
        if(id!=6)for(size_t p=0;p<size;p+=6)if(copy[p+3]>94||copy[p+5]>4)return 8;
        NSString *name=[NSString stringWithFormat:@"grid-%d-%d.lzfse",id,w];
        if(!save([dir stringByAppendingPathComponent:name],copy.data(),size))return 9;
        [result JSValueRef]; // Hold the JS wrapper through the copy above.
    }
    // Keep the hardscape grids interchangeable with the old Site format.
    // Plant paths use normalized coordinates and are baked once per habitat.
    JSValue *scenery=[js evaluateScript:
        @"(id => (id === 2 ? gardenTerrain : id === 7 ? iwagumiTerrain : bayTerrain))"];
    for(int id:{2,7,11})@autoreleasepool{
        JSValue *maker=[scenery callWithArguments:@[@(id)]];
        const int w=Density::aquariumColumns(1);
        JSValue *parts=[maker callWithArguments:@[@(w),@(rowsFor(w))]][@"plants"];
        NSArray *roots=[parts[@"roots"] toArray];
        NSArray *strokes=[parts[@"strokes"] toArray];
        if(failed||!roots.count||roots.count>Plants::maxRoots||
           !strokes.count||strokes.count>Plants::maxStrokes)return 12;
        auto plants=std::make_unique<Plants>();
        plants->version=Plants::format;
        plants->backdrop=id;
        plants->rootCount=uint32_t(roots.count);
        plants->strokeCount=uint32_t(strokes.count);
        auto ink=[](NSNumber *v){return uint8_t(std::round(clip(v.doubleValue)*255.));};
        for(NSUInteger n=0;n<roots.count;n++){
            NSArray<NSNumber *> *r=roots[n];
            if(r.count!=4)return 12;
            plants->roots[n]={r[0].floatValue,r[1].floatValue,r[2].floatValue,r[3].floatValue};
        }
        for(NSUInteger n=0;n<strokes.count;n++){
            NSArray<NSNumber *> *p=strokes[n];
            if(p.count!=17||p[8].intValue<0||p[8].intValue>=int(roots.count)||
               p[16].intValue<0||p[16].intValue>Plants::Grass)return 12;
            plants->strokes[n]={p[0].floatValue,p[1].floatValue,p[2].floatValue,p[3].floatValue,
                p[4].floatValue,p[5].floatValue,p[6].floatValue,p[7].floatValue,p[8].unsignedShortValue,
                {ink(p[9]),ink(p[10]),ink(p[11])},{ink(p[12]),ink(p[13]),ink(p[14])},
                ink(p[15]),p[16].unsignedCharValue,{}};
        }
        NSString *name=[NSString stringWithFormat:@"plants-%d.lzfse",id];
        if(!plants->valid()||!save([dir stringByAppendingPathComponent:name],plants.get(),sizeof(Plants)))return 12;
    }
    for(int id:{old,creek,garden,haoliang}){
        School school{};school.habitatID=id;school.seedTank();
        auto route=std::make_unique<Route>();
        if(!sampleRoute(*route,school))return 10;
        NSString *name=[NSString stringWithFormat:@"route-%d.lzfse",id];
        if(!save([dir stringByAppendingPathComponent:name],route.get(),sizeof(Route)))return 11;
    }
    return 0;
}}
