// Bake the two spring beds and three gallery pieces once, at each native
// letter density. Only their compact material fields ship with the app.
#import <Foundation/Foundation.h>
#include <compression.h>
#include <cstdio>
#include <cstring>
#include "Aquarium/Tank.hpp"
#include "Density.hpp"
#include "../Assets/Aquarium/Sunlit/Atelier.hpp"
#include "../Assets/Aquarium/Sunlit/Shoal.hpp"
#include "../Assets/Aquarium/Sunlit/Grove.hpp"

namespace {
using namespace aquarium;
bool store(NSString *dir,NSString *file,const void *source,size_t length){
    const auto *bytes=static_cast<const uint8_t *>(source);
    std::vector<uint8_t> packed(length+4096),proof(length+1);
    auto n=compression_encode_buffer(packed.data(),packed.size(),bytes,length,nullptr,COMPRESSION_LZFSE);
    if(!n||compression_decode_buffer(proof.data(),proof.size(),packed.data(),n,nullptr,COMPRESSION_LZFSE)!=length||
       memcmp(bytes,proof.data(),length)!=0)return false;
    return [[NSData dataWithBytes:packed.data() length:n] writeToFile:[dir stringByAppendingPathComponent:file] atomically:YES];
}
int bake(NSString *dir,int key){
    std::unique_ptr<Plants> reference;
    for(int level=0;level<Density::aquariumLevels;++level)@autoreleasepool{
        const int w=Density::aquariumColumns(level),h=rowsFor(w);
        std::vector<Site> chart(size_t(w)*h);
        if(key<=13){
            auto stems=std::make_unique<Plants>();
            if(key==12)sunbank::shoal(w,h,chart.data(),*stems);
            else springgrove::grove(w,h,chart.data(),*stems);
            if(!stems->valid() || stems->backdrop!=unsigned(key))return 10;
            if(!reference)reference=std::move(stems);
            else if(std::memcmp(reference.get(),stems.get(),sizeof(Plants)))return 11;
        }else{
            std::vector<uint8_t> ink(4*chart.size()),kind(chart.size());
            atelier::paint(key-14,w,h,ink.data(),kind.data());
            for(size_t i=0;i<chart.size();i++)
                chart[i]={ink[i*4],ink[i*4+1],ink[i*4+2],ink[i*4+3],-127,kind[i]};
        }
        for(const auto& c:chart)if(c.glyph>94||c.tag>(key<=13?4:9))return 12;
        auto name=[NSString stringWithFormat:@"grid-%d-%d.lzfse",key,w];
        if(!store(dir,name,chart.data(),sizeof(Site)*chart.size()))return 13;
    }
    if(reference){
        auto name=[NSString stringWithFormat:@"plants-%d.lzfse",key];
        if(!store(dir,name,reference.get(),sizeof(Plants)))return 14;
    }
    return 0;
}
}
int main(int argc,char **argv){@autoreleasepool{
    if(argc!=2)return 2;
    for(int key=12;key<=16;key++){
        int result=bake(@(argv[1]),key);
        if(result){fprintf(stderr,"Invalid spring or gallery asset %d (%d)\n",key,result);return result;}
    }
    puts("Baked five scenes at six densities, with two articulated plant beds.");
    return 0;
}}
