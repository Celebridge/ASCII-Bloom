#include "Aquarium/Playback.hpp"

// One active aquarium per renderer. Each display and the picker can have
// a different grid. Switching mode releases the CPU buffers immediately;
// Metal retains only the textures still used by submitted work.
struct AquaState {
    std::unique_ptr<aquarium::Painter> player;
    std::unique_ptr<aquarium::Route> route;
    std::vector<aquarium::Site> sites;
    id<MTLTexture> slots[3]{};
    Mode mode{};
    int width=0, background=-1;

    bool decode(NSString *root,NSString *key,void *out,size_t size){
        NSString *path=[root stringByAppendingPathComponent:key];
        NSData *source=[NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];
        if(!source.length)return false;
        size_t n=compression_decode_buffer(static_cast<uint8_t*>(out),size,
            static_cast<const uint8_t*>(source.bytes),source.length,nullptr,COMPRESSION_LZFSE);
        return n==size;
    }
    bool prepare(NSString *root,Mode next,int w,AquaOptions options){
        if(mode!=next || width!=w || !player){
            player.reset();
            background=-1;
            if(width!=w)for(auto& image:slots)image=nil;
            if(mode!=next)route.reset();
            mode=next;width=w;
            player=aquarium::painter(mode,w);
            if(!player)return false;
        }
        if(mode==Mode::Arowana)return true;
        const int id=int(mode)-int(Mode::Amber);
        const int variant=mode==Mode::Haoliang?6:id+(options.close(mode)?3:0);
        if(background==variant)return true;
        if(!route){
            auto table=std::make_unique<aquarium::Route>();
            aquarium::School stock{};stock.habitatID=id;stock.seedTank();
            if(!decode(root,[NSString stringWithFormat:@"route-%d.lzfse",id],table.get(),sizeof(*table))
                || !table->valid(stock.number))return false;
            route=std::move(table);
        }
        if(mode==Mode::Haoliang){
            size_t bytes=0;
            void *dest=player->river(bytes);
            if(!dest || !decode(root,[NSString stringWithFormat:@"grid-6-%d.lzfse",w],dest,bytes)
                || !player->scenery(nullptr,route.get()))return false;
            background=variant;return true;
        }
        std::vector<aquarium::Site> field(w*aquarium::rowsFor(w));
        if(!decode(root,[NSString stringWithFormat:@"grid-%d-%d.lzfse",variant,w],
                field.data(),field.size()*sizeof(aquarium::Site)))return false;
        if(!player->scenery(field.data(),route.get()))return false;
        sites.swap(field);background=variant;
        return true;
    }
    bool encode(id<MTLDevice> device,id<MTLRenderPipelineState> pipeline,
                id<MTLCommandBuffer> cmd,id<MTLTexture> out,id<MTLTexture> atlas,
                unsigned index,double seconds,float gain,Atmosphere look,AquaOptions options,
                AquaCue cue,aquarium::Pointer pointer){
        if(!pipeline || !std::isfinite(seconds) || fabs(seconds)>1e10)return false;
        if(!options.pointer || options.close(mode))pointer={};
        const float aspect=float(out.width)/float(out.height);
        if(pointer.inside){
            double x=.5+(pointer.x-.5)*std::max(1.f,aspect/1.96f);
            double y=.5+(pointer.y-.5)*std::max(1.f,1.50f/aspect);
            if(x<0 || x>1 || y<0 || y>1)pointer={};
            else {pointer.x=x;pointer.y=y;}
        }
        auto frame=player->draw(seconds,options,cue,pointer);
        if(!frame.cells)return false;
        if(!slots[index]){
            auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                width:frame.columns height:frame.rows mipmapped:NO];
            d.usage=MTLTextureUsageShaderRead;d.storageMode=MTLStorageModeShared;
            slots[index]=[device newTextureWithDescriptor:d];
            if(!slots[index])return false;
        }
        auto grid=slots[index];
        [grid replaceRegion:MTLRegionMake2D(0,0,frame.columns,frame.rows) mipmapLevel:0
                  withBytes:frame.cells bytesPerRow:frame.columns*4];
        MTLRenderPassDescriptor *pass=[MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture=out;
        pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
        pass.colorAttachments[0].storeAction=MTLStoreActionStore;
        id<MTLRenderCommandEncoder> enc=[cmd renderCommandEncoderWithDescriptor:pass];
        if(!enc)return false;
        [enc setRenderPipelineState:pipeline];
        [enc setFragmentTexture:atlas atIndex:0];
        [enc setFragmentTexture:grid atIndex:1];
        const float lod=std::max(0.f,log2f(64.f*frame.rows*.61f/out.height)-.21f);
        const float settings[]={lod,gain,look.quiet,look.wake,look.lift,aspect,mode==Mode::Haoliang?1.f:0.f};
        [enc setFragmentBytes:settings length:sizeof(settings) atIndex:0];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [enc endEncoding];return true;
    }
};
