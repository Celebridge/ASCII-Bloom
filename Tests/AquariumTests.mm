#import "Renderer.h"
#import "PlaybackAnchor.h"
#include "Aquarium/Playback.hpp"
#include "Density.hpp"
#include "Catalog.hpp"
#include <algorithm>
#include <array>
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
static int streamPatch(const Bytes& pixels,int width,int x,int y){
    constexpr int patchWidth=48,patchHeight=36;
    std::array<int,patchWidth*patchHeight> light;
    for(int j=0;j<patchHeight;j++)for(int i=0;i<patchWidth;i++){
        const auto p=4*((y+j)*width+x+i);
        light[j*patchWidth+i]=54*pixels[p+2]+183*pixels[p+1]+19*pixels[p];
    }
    // The lower quartile sees the broad background behind the thin crests.
    const auto quartile=light.begin()+light.size()/4;
    std::nth_element(light.begin(),quartile,light.end());
    return *quartile;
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
        for(int level=0;level<Density::aquariumLevels;level++){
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
        assert((response==ref)==(m==Mode::Arowana));assert(frame(r,out,m,300.33)==response);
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
        assert((frame(r,out,m,t+.28)==frame(fresh,out,m,t+.28))==(m==Mode::Arowana));
        [r leaveAquarium];r.aquarium={};
        assert(frame(r,out,m,t+18)==frame(fresh,out,m,t+18));
        for(auto size:{CGSizeMake(852,568),CGSizeMake(344,619),CGSizeMake(1300,540)}){
            auto texture=makeTarget(gpu,size.width,size.height);
            auto snap=frame(r,texture,m,361.21);
            assert(snap==frame(fresh,texture,m,361.21));
        }
        printf("%s: six densities, pose/seek, paused, tap, pointer, lock, wake and aspect ratios; seam %.4f\n",spec.id,seam);
        fflush(stdout);
    }
    for(Mode mode:{Mode::Studio,Mode::Arowana})for(int variety=0;variety<3;variety++)@autoreleasepool{
        auto still=create(),guided=create();
        auto dragon=aquarium::emptyPlan(4);assert(aquarium::change(dragon,32+variety,1));
        still.studioPlan=guided.studioPlan=dragon;
        AquaOptions opt;opt.strain=variety;still.aquarium=opt;opt.pointer=true;guided.aquarium=opt;
        AquaCue knock;knock.trigger(mode,false,6.,.37,.74);guided.aquariumCue=knock;
        Bytes first;
        for(int i=0;i<24;i++){
            double t=5.91+i*.113;
            [guided aquariumPointer:CGPointMake(.5+.44*cos(i*.8),.25+.2*sin(i*.7)) speed:i%2?4.6:.12];
            auto quiet=frame(still,out,mode,t);
            assert(frame(guided,out,mode,t)==quiet);
            if(i==0)first=quiet;
            if(i==23)assert(delta(first,quiet)>.25);
        }
    }
    puts("Three arowanas, preset and custom tank: mouse and taps leave every frame unchanged.");
    auto stream=create();stream.studioPlan=aquarium::emptyPlan(1);
    for(int level=0;level<Density::aquariumLevels;level++){
        [stream setDensity:level forMode:Mode::Studio];
        auto last=frame(stream,out,Mode::Studio,1.);
        for(double time:{1.5,2.,2.5,3.}){
            auto moving=frame(stream,out,Mode::Studio,time);
            assert(moving!=last);
            for(int y=72;y+36<int(out.height)/2;y+=36)for(int x=48;x+48<int(out.width);x+=48){
                const int a=streamPatch(last,int(out.width),x,y);
                const int b=streamPatch(moving,int(out.width),x,y);
                assert(std::abs(a-b)<3*256);
            }
            last.swap(moving);
        }
    }
    puts("Shallow Stream: current stays visible without broad water shifts at all six densities.");
    for(int h:{12,13,14,15,16,17,18,19})@autoreleasepool{
        auto p=aquarium::recommended(h);
        auto study=create();
        study.studioPlan=p;
        AquaOptions o;o.pointer=true;study.aquarium=o;
        Bytes old;
        for(int n:{0,1,2,3,4,5,3}){
            [study setDensity:n forMode:Mode::Studio];
            auto ink=frame(study,out,Mode::Studio,3.93);
            assert(old.empty()||ink!=old);
            auto other=frame(study,out,Mode::Studio,4.93);
            assert(ink!=other);
            [study aquariumPointer:CGPointMake(.44,.35) speed:2.7];
            AquaCue cue;cue.trigger(Mode::Studio,false,3.89,.44,.35);
            study.aquariumCue=cue;
            assert(frame(study,out,Mode::Studio,3.93)==ink);
            old.swap(ink);
        }
        // Independent camera, fin type and light edits must not rewind the surface.
        auto changed=p;changed.framing=0;
        study.studioPlan=changed;assert(frame(study,out,Mode::Studio,3.93)!=old);
        changed=p;changed.illumination=0;
        study.studioPlan=changed;assert(frame(study,out,Mode::Studio,3.93)!=old);
        study.studioPlan=p;assert(frame(study,out,Mode::Studio,3.93)==old);
        study.studioPlan=aquarium::recommended(1);
        assert(frame(study,out,Mode::Studio,3.93)!=old);
        study.studioPlan=p;
        assert(frame(study,out,Mode::Studio,3.93)==old);
    }
    puts("All eight single-fish settings render at every density, ignore pointer input and restore their original frames.");
    // A switched scene must not sample the previous reef. Exercise the
    // same player as the menu, including a suspended frame and a seek to
    // a large media timestamp. The two views keep independent clocks.
    auto ocean=create();
    constexpr double at=921253.4375;
    for(int h:{20,8,21,3,20})@autoreleasepool{
        auto plan=aquarium::recommended(h);
        if(h==8){
            plan=aquarium::emptyPlan(8);
            assert(aquarium::change(plan,50,15)&&aquarium::change(plan,51,14));
        }
        ocean.studioPlan=plan;
        auto separate=create();
        separate.studioPlan=plan;
        [ocean setDensity:3 forMode:Mode::Studio];
        [separate setDensity:3 forMode:Mode::Studio];
        const auto baseline=frame(ocean,out,Mode::Studio,at);
        assert(frame(separate,out,Mode::Studio,at)==baseline);
        [ocean setDensity:5 forMode:Mode::Studio];
        assert(frame(ocean,out,Mode::Studio,at)!=baseline);
        [ocean setDensity:3 forMode:Mode::Studio];
        assert(frame(ocean,out,Mode::Studio,at)==baseline);
        const auto next=frame(separate,out,Mode::Studio,at+.375);
        AquaCue tap;tap.trigger(Mode::Studio,false,at,.781,.448);
        ocean.aquariumCue=tap;
        auto stirred=frame(ocean,out,Mode::Studio,at+.375);
        assert(stirred!=next && frame(ocean,out,Mode::Studio,at+.375)==stirred);
        ocean.aquariumCue={};
        assert(frame(ocean,out,Mode::Studio,at+11.)==frame(separate,out,Mode::Studio,at+11.));
    }
    puts("Reef switching, mixed shoals, density changes, taps, pause and seek replay verified.");
    puts("Aquarium renderer and playback tests passed.");
}}
