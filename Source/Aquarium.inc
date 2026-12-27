#include "Aquarium/Playback.hpp"

// One active aquarium per renderer. Each display and the picker can have
// a different grid. Switching mode releases the CPU buffers immediately;
// Metal retains only the textures still used by submitted work.
struct AquaState {
    // Motion belongs to the inhabitants, not the size of the character grid.
    std::shared_ptr<aquarium::Exhibit> swimmers;
    std::unique_ptr<aquarium::Painter> player;
    std::unique_ptr<aquarium::Route> route;
    std::unique_ptr<aquarium::ReefCourse> course;
    std::vector<aquarium::Site> sites;
    std::unique_ptr<aquarium::Plants> plants;
    id<MTLTexture> slots[3]{};
    Mode mode{};
    int width=0, background=-1,layout=-1;

    bool decode(NSString *root,NSString *key,void *out,size_t size){
        NSString *path=[root stringByAppendingPathComponent:key];
        NSData *source=[NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];
        if(!source.length)return false;
        size_t n=compression_decode_buffer(static_cast<uint8_t*>(out),size,
            static_cast<const uint8_t*>(source.bytes),source.length,nullptr,COMPRESSION_LZFSE);
        return n==size;
    }
    static std::unique_ptr<aquarium::Plants> loadPlants(NSString *root,int backdrop){
        if(backdrop!=2&&backdrop!=7&&backdrop!=11&&backdrop!=12&&backdrop!=13)return nullptr;
        NSString *path=[root stringByAppendingPathComponent:
            [NSString stringWithFormat:@"plants-%d.lzfse",backdrop]];
        NSData *source=[NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];
        constexpr size_t size=sizeof(aquarium::Plants);
        if(!source.length||source.length>size+4096)return nullptr;
        // Reserve one extra byte to distinguish an exact payload from an
        // oversized stream truncated at the destination capacity.
        std::vector<uint8_t> bytes(size+1);
        const size_t n=compression_decode_buffer(bytes.data(),bytes.size(),
            static_cast<const uint8_t*>(source.bytes),source.length,nullptr,COMPRESSION_LZFSE);
        if(n!=size)return nullptr;
        auto data=std::make_unique<aquarium::Plants>();
        memcpy(data.get(),bytes.data(),size);
        if(data->backdrop!=uint32_t(backdrop)||!data->valid())return nullptr;
        return data;
    }
    bool prepare(NSString *root,Mode next,int w,AquaOptions options,const aquarium::Plan& plan){
        const bool custom=next==Mode::Studio;
        if(custom&&!aquarium::valid(plan))return false;
        const int design=custom?plan.habitat:-1;
        if(mode!=next || width!=w || layout!=design || !player){
            player.reset();
            if(layout!=design||mode!=next)swimmers.reset();
            background=-1;
            if(width!=w)for(auto& image:slots)image=nil;
            if(mode!=next||layout!=design){route.reset();course.reset();}
            mode=next;width=w;layout=design;
            sites.clear();
            plants.reset();
            player=aquarium::painter(mode,w,layout);
            if(!player)return false;
            if(custom && layout!=4 && !aquarium::bettaHabitat(layout)){
                if(!swimmers)swimmers=std::make_shared<aquarium::Exhibit>();
                player->setExhibit(swimmers);
            }
        }
        if(custom)player->setPlan(plan);
        if(mode==Mode::Arowana||layout==4)return true;
        const int id=int(mode)-int(Mode::Amber);
        const int variant=custom?aquarium::backdrop(layout):
            mode==Mode::Haoliang?6:id+(options.close(mode)?3:0);
        if(background==variant)return true;
        if(custom&&aquarium::reefRun(design)){
            if(!course){
                auto c=std::make_unique<aquarium::ReefCourse>();
                if(!decode(root,[NSString stringWithFormat:@"course-%d.lzfse",design],c.get(),sizeof(*c))
                        ||!c->valid(design))return false;
                course=std::move(c);
            }
            player->setReef(&course->obstacles);
        }else if((!custom||aquarium::usesSchool(design)) && !route){
            const int source=custom?aquarium::haoliang:id;
            auto table=std::make_unique<aquarium::Route>();
            aquarium::School stock{};stock.habitatID=source;stock.seedTank();
            if(!decode(root,[NSString stringWithFormat:@"route-%d.lzfse",source],table.get(),sizeof(*table))
                || !table->valid(stock.number))return false;
            route=std::move(table);
        }
        if(variant==6){
            size_t bytes=0;
            void *dest=player->river(bytes);
            if(!dest || !decode(root,[NSString stringWithFormat:@"grid-6-%d.lzfse",w],dest,bytes)
                || !player->scenery(nullptr,route.get()))return false;
            background=variant;return true;
        }
        std::vector<aquarium::Site> field(w*aquarium::rowsFor(w));
        if(!decode(root,[NSString stringWithFormat:@"grid-%d-%d.lzfse",variant,w],
                field.data(),field.size()*sizeof(aquarium::Site)))return false;
        if(!player->scenery(field.data(),course?&course->path:route.get()))return false;
        plants=loadPlants(root,variant);
        player->setPlants(plants.get());
        sites.swap(field);background=variant;
        return true;
    }
    bool encode(id<MTLDevice> device,id<MTLRenderPipelineState> pipeline,
                id<MTLCommandBuffer> cmd,id<MTLTexture> out,id<MTLTexture> atlas,
                unsigned index,double seconds,float gain,Atmosphere look,AquaOptions options,
                AquaCue cue,aquarium::Pointer pointer){
        if(!pipeline || !std::isfinite(seconds) || fabs(seconds)>1e10)return false;
        if(!options.pointer || options.close(mode) || !AquaOptions::interactive(mode,layout))pointer={};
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
        const float settings[]={lod,gain,look.quiet,look.wake,look.lift,aspect,mode==Mode::Haoliang?1.f:0.f,
                                mode==Mode::Studio&&aquarium::sunny(layout)?1.f:0.f};
        [enc setFragmentBytes:settings length:sizeof(settings) atIndex:0];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [enc endEncoding];return true;
    }
};
