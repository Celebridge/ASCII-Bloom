// Build on macOS with system JavaScriptCore. Only the original geometric
// drawing programs are evaluated. The app contains no script interpreter.
#import <Foundation/Foundation.h>
#import <JavaScriptCore/JavaScriptCore.h>
#include <compression.h>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "Aquarium/Track.hpp"
#include "Density.hpp"
using namespace aquarium;

static bool save(NSString *path,const void* raw,size_t size){
    std::vector<uint8_t> bytes(size+4096);
    size_t n=compression_encode_buffer(bytes.data(),bytes.size(),static_cast<const uint8_t*>(raw),
        size,nullptr,COMPRESSION_LZFSE);
    if(!n)return false;
    return [[NSData dataWithBytes:bytes.data() length:n] writeToFile:path atomically:YES];
}
int main(int argc,char**argv){@autoreleasepool{
    if(argc!=2)return 2;
    NSString *dir=@(argv[1]);
    JSContext *js=[JSContext new];
    __block bool failed=false;
    js.exceptionHandler=^(JSContext*,JSValue *exception){NSLog(@"%@",exception);failed=true;};
    for(NSString *name in @[@"amber",@"creek",@"garden",@"near",@"land",@"haoliang"]){
        NSString *path=[NSString stringWithFormat:@"Assets/Aquarium/%@.js",name];
        NSString *code=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
        if(!code.length)return 3;
        [js evaluateScript:code];
        if(failed)return 4;
    }
    JSValue *make=[js evaluateScript:@"(function(w,h,i){if(i===6)return haoliangTerrain(w,h);const a=new Uint8Array(6*w*h);bakeScenery(w,h,a,i);return a;})"];
    for(int level=0;level<4;++level)for(int id=0;id<7;id++)@autoreleasepool{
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
        if(id!=6)for(size_t p=0;p<size;p+=6)if(copy[p+3]>94||copy[p+5]>4)return 8;
        NSString *name=[NSString stringWithFormat:@"grid-%d-%d.lzfse",id,w];
        if(!save([dir stringByAppendingPathComponent:name],copy.data(),size))return 9;
        [result JSValueRef]; // Hold the JS wrapper through the copy above.
    }
    for(int id:{old,creek,garden,haoliang}){
        School school{};school.habitatID=id;school.seedTank();
        if(school.number>maxSchool)return 10;
        auto route=std::make_unique<Route>();
        for(int blk=0;blk<blocks;blk++){
            school.time=double(blk*stride)/hz;
            auto &target=route->sample[blk];
            for(int n=0;n<school.number;n++)target.fish[n].save(school.shoal[n]);
            if(blk+1<blocks)for(int frame=0;frame<stride;frame++)school.step(1./hz);
        }
        NSString *name=[NSString stringWithFormat:@"route-%d.lzfse",id];
        if(!route->valid(school.number) || !save([dir stringByAppendingPathComponent:name],route.get(),sizeof(Route)))return 11;
    }
    return 0;
}}
