// Each backdrop has its own Metal library. Compile it on first use only,
// then retain pipelines and a single grid shared by the four works.
#include "TrainAtlas.hpp"
struct NightFrame {
    float time, period, aspect, quiet, wake, progress, lift;
};
static_assert(sizeof(NightFrame)==28);
struct NocturneState {
    id<MTLComputePipelineState> pipelines[4]{};
    id<MTLRenderPipelineState> letters=nil;
    id<MTLTexture> cells=nil,cabin=nil;

    // Only the Night Train character pass can see the river and cabin layers.
    bool prepareCabin(id<MTLCommandBuffer> cmd,NSString *root){
        if(cabin)return true;
        NSString *path=[root isEqual:@"Source"]?@"build/TrainCabin.rgba":
            [root stringByAppendingPathComponent:@"TrainCabin.rgba"];
        NSData *data=[NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];
        if(data.length!=trainAtlas::size){NSLog(@"Missing or invalid train material at %@",path);return false;}
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
            width:trainAtlas::width height:trainAtlas::height mipmapped:YES];
        desc.mipmapLevelCount=4;
        desc.usage=MTLTextureUsageShaderRead;
        cabin=[cmd.device newTextureWithDescriptor:desc];
        if(!cabin)return false;
        [cabin replaceRegion:MTLRegionMake2D(0,0,trainAtlas::width,trainAtlas::height)
            mipmapLevel:0 withBytes:data.bytes bytesPerRow:trainAtlas::width*trainAtlas::channels];
        auto blit=[cmd blitCommandEncoder];
        if(!blit){cabin=nil;return false;}
        [blit generateMipmapsForTexture:cabin];[blit endEncoding];
        return true;
    }

    bool prepare(id<MTLDevice> device,NSString *root,int index){
        if(pipelines[index])return true;
        NSError *error=nil;
        auto read=[&](NSString *name){
            return [NSString stringWithContentsOfFile:[root stringByAppendingPathComponent:name]
                                             encoding:NSUTF8StringEncoding error:&error];
        };
        NSString *common=read(@"Nocturne.metal");
        NSString *name=@[@"Rain.metal",@"Train.metal",@"Whale.metal",@"Snow.metal"][index];
        NSString *scene=read(name);
        if(!common||!scene){NSLog(@"Nocturne source: %@",error);return false;}
        NSString *feature=index==int(Mode::Train)-int(Mode::Rain)?@"#define BLOOM_TRAIN 1\n":@"";
        auto source=[NSString stringWithFormat:@"%@%@\n#line 1 \"%@\"\n%@",feature,common,name,scene];
        auto lib=[device newLibraryWithSource:source options:nil error:&error];
        if(!lib){NSLog(@"%@: %@",name,error);return false;}
        if(!letters){
            auto desc=[MTLRenderPipelineDescriptor new];
            desc.vertexFunction=[lib newFunctionWithName:@"nightVertex"];
            desc.fragmentFunction=[lib newFunctionWithName:@"nightLetter"];
            desc.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
            letters=[device newRenderPipelineStateWithDescriptor:desc error:&error];
            if(!letters){NSLog(@"Nocturne type: %@",error);return false;}
        }
        auto fn=[lib newFunctionWithName:@"nightCells"];
        if(!fn)return false;
        pipelines[index]=[device newComputePipelineStateWithFunction:fn error:&error];
        if(!pipelines[index])NSLog(@"%@: %@",name,error);
        return pipelines[index]!=nil;
    }
    bool encode(id<MTLCommandBuffer> cmd,id<MTLTexture> target,id<MTLTexture> atlas,
                NSString *root,Mode mode,int level,float time,float brightness,Atmosphere look){
        const int index=int(mode)-int(Mode::Rain);
        if(!prepare(cmd.device,root,index))return false;
        if(mode==Mode::Train && !prepareCabin(cmd,root))return false;
        const float aspect=float(target.width)/target.height;
        const unsigned standard=576+144*level;
        const unsigned h=unsigned(roundf(standard*.35f));
        const unsigned w=std::clamp(unsigned(roundf(standard*aspect*9/16)),32u,4096u);
        if(!cells || cells.width!=w || cells.height!=h){
            auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG32Uint
                width:w height:h mipmapped:NO];
            d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;
#ifdef BLOOM_NIGHT_TEST
            d.storageMode=MTLStorageModeShared;
#else
            d.storageMode=MTLStorageModePrivate;
#endif
            cells=[cmd.device newTextureWithDescriptor:d];
            if(!cells)return false;
        }
        const float period=scenePeriod(mode);
        time=fmodf(time,period);
        if(time<0)time+=period;
        const NightFrame frame={time,period,aspect,look.quiet,look.wake,look.progress,look.lift};
        auto ce=[cmd computeCommandEncoder];
        if(!ce)return false;
        [ce setComputePipelineState:pipelines[index]];
        [ce setTexture:cells atIndex:0];
        if(mode==Mode::Train)[ce setTexture:cabin atIndex:1];
        [ce setBytes:&frame length:sizeof(frame) atIndex:0];
        [ce dispatchThreadgroups:MTLSizeMake((w+15)/16,(h+15)/16,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
        [ce endEncoding];

        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture=target;
        pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
        pass.colorAttachments[0].storeAction=MTLStoreActionStore;
        auto enc=[cmd renderCommandEncoderWithDescriptor:pass];
        if(!enc)return false;
        simd_float2 ink={brightness,std::max(0.f,log2f(64.f*h*.61f/target.height)-.21f)};
        [enc setRenderPipelineState:letters];
        [enc setFragmentTexture:atlas atIndex:0];
        [enc setFragmentTexture:cells atIndex:1];
        [enc setFragmentBytes:&ink length:sizeof(ink) atIndex:0];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [enc endEncoding];
        return true;
    }
};
