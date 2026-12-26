#import "Renderer.h"
#import "PlaybackAnchor.h"
#include "Aquarium/Playback.hpp"
#include "Density.hpp"
#include "Catalog.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using Bytes=std::vector<unsigned char>;
static id<MTLTexture> makeTarget(id<MTLDevice> device,int w,int h){
    auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                                                            width:w height:h mipmapped:NO];
    d.storageMode=MTLStorageModeShared;
    d.usage=MTLTextureUsageRenderTarget;
    return [device newTextureWithDescriptor:d];
}
static Bytes frame(Renderer* r,id<MTLTexture> out,Mode mode,double time,float light=1){
    const int w=int(out.width),h=int(out.height);
    r.aquariumTime=time;
    assert([r renderTo:out drawable:nil time:float(time) mode:mode brightness:light]);
    Bytes b(w*h*4);
    [out getBytes:b.data() bytesPerRow:4*w fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];
    size_t ink=0;
    for(size_t i=0;i<b.size();i+=4){
        assert(b[i+3]==255);
        ink+=b[i]+b[i+1]+b[i+2]>24;
    }
    assert(ink>size_t(w*h/30));
    return b;
}
static double delta(const Bytes& a,const Bytes& b){
    assert(a.size()==b.size());
    double sum=0;
    for(size_t i=0;i<a.size();i++)sum+=std::abs(int(a[i])-int(b[i]));
    return sum/a.size();
}
static void choices(){
    Playback clock;
    assert(!readPlaybackAnchor(clock,nil,999,.5));
    assert(!readPlaybackAnchor(clock,@[@1,@2,@3],999,.5));
    assert(!readPlaybackAnchor(clock,@[@300,@1000,@.5],999,.5));
    assert(readPlaybackAnchor(clock,@[@300,@1000,@.5],1020,.5));
    assert(clock.cursor(1020)==310);
    assert(!readPlaybackAnchor(clock,@[@(NAN),@1000,@.5],1020,.5));
    assert(!readPlaybackAnchor(clock,@[@300,@1000,@0],1020,0));
    for(unsigned v=0;v<=256;v++){
        AquaOptions a=AquaOptions::decode(v);
        assert(a.packed()==(AquaOptions::valid(v)?v:0));
        assert(!a.close(Mode::Arowana)&&!a.close(Mode::Haoliang));
        a.setClose(Mode::Garden,true);a.setClose(Mode::Arowana,true);
        assert(a.close(Mode::Garden)&&!a.close(Mode::Arowana));
    }
    assert(!AquaOptions{}.pointer);
}
int main(){@autoreleasepool{
    choices();
    auto gpu=MTLCreateSystemDefaultDevice();assert(gpu);
    auto create=[&](){return [[Renderer alloc]initWithDevice:gpu shader:@"Source/Ink.metal"];};
    auto r=create();assert(r);
    auto out=makeTarget(gpu,960,540);
    for(const auto& spec:catalog)if(isAquarium(spec.mode))@autoreleasepool{
        auto m=spec.mode;
        constexpr double t=1234567.123456;
        r.aquarium={};r.aquariumCue={};r.atmosphere={};
        Bytes preceding;
        for(int level=0;level<4;level++){
            [r setDensity:level forMode:m];
            auto a=frame(r,out,m,t);
            assert(preceding.empty()||delta(a,preceding)>.32);
            assert(frame(r,out,m,t)==a);
            preceding=a;
        }
        [r setDensity:1 forMode:m];
        auto normal=frame(r,out,m,t);
        assert(frame(r,out,m,t+1./48.)!=normal);
        assert(frame(r,out,m,t,.55)!=normal);
        Playback p;p.present(Stage::Locked,100);r.atmosphere=p.frame(102).look;
        auto lock=frame(r,out,m,t);assert(delta(normal,lock)>.5);
        p.wake(102);r.atmosphere=p.frame(103).look;
        assert(frame(r,out,m,t)!=lock);
        r.atmosphere={};
        auto fresh=create();assert(frame(fresh,out,m,t)==normal);
        auto before=frame(r,out,m,719.99999),after=frame(r,out,m,720.);
        double seam=delta(before,after);
        assert(seam<.45);
        assert(frame(fresh,out,m,720.)==after);
        auto ref=frame(r,out,m,300.33);
        AquaCue cue;cue.trigger(m,false,300);r.aquariumCue=cue;
        auto response=frame(r,out,m,300.33);
        assert(response!=ref);assert(frame(r,out,m,300.33)==response);
        r.aquariumCue={};
        if(m==Mode::Arowana){
            Bytes seen[3];
            for(int k=0;k<3;k++){
                AquaOptions o;o.strain=k;r.aquarium=o;
                seen[k]=frame(r,out,m,.4);
                for(int i=0;i<k;i++)assert(delta(seen[k],seen[i])>1.);
                // The rear glass is always visible, even on a bare tank.
                size_t i=(out.width*200+20)*4;
                assert(seen[k][i]>seen[k][i+2] && seen[k][i+1]>1);
            }
            r.aquarium={};
        }else if(AquaOptions::bit(m)){
            AquaOptions o;o.setClose(m,true);r.aquarium=o;
            assert(delta(normal,frame(r,out,m,t))>4);
            r.aquarium={};assert(frame(r,out,m,t)==normal);
            cue={};cue.trigger(m,true,1.);r.aquariumCue=cue;
            assert(frame(r,out,m,4.)!=frame(fresh,out,m,4.));
            r.aquariumCue={};
        }
        [r aquariumPointer:CGPointMake(.6,.4) speed:3.];
        assert(frame(r,out,m,t)==normal); // Disabled unless explicitly enabled.
        AquaOptions o;o.pointer=true;r.aquarium=o;
        [r aquariumPointer:CGPointMake(.55,.5) speed:4.];
        frame(r,out,m,t);
        assert(frame(r,out,m,t+.28)!=frame(fresh,out,m,t+.28));
        [r leaveAquarium];r.aquarium={};
        assert(frame(r,out,m,t+18)==frame(fresh,out,m,t+18));
        for(auto size:{CGSizeMake(852,568),CGSizeMake(344,619),CGSizeMake(1300,540)}){
            auto texture=makeTarget(gpu,size.width,size.height);
            auto snap=frame(r,texture,m,361.21);
            assert(snap==frame(fresh,texture,m,361.21));
        }
        printf("%s: four densities, pose/seek, paused, tap, pointer, lock, wake and aspect ratios; seam %.4f\n",spec.id,seam);
        fflush(stdout);
    }
    puts("Aquarium renderer and playback tests passed.");
}}
