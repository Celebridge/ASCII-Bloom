#import "Renderer.h"
#include "Playback.hpp"
#import <ImageIO/ImageIO.h>

// Standalone, deterministic offscreen renderer for inspecting the same Metal
// pipeline as the wallpaper, without creating a window or reading the screen.
int main(int argc, char **argv) {
    @autoreleasepool {
        if(argc!=6 && argc!=10) { fprintf(stderr,"preview file width height seconds mode(2-14) [x y cropWidth cropHeight]\n"); return 2; }
        NSURL *url=[NSURL fileURLWithPath:@(argv[1])];
        int w=atoi(argv[2]),h=atoi(argv[3]);
        float time=atof(argv[4]); Mode mode=Mode(atoi(argv[5]));
        int x=0,y=0,cw=w,ch=h;
        if(argc==10) { x=atoi(argv[6]);y=atoi(argv[7]);cw=atoi(argv[8]);ch=atoi(argv[9]); }
        if(x<0 || y<0 || cw<1 || ch<1 || cw>w-x || ch>h-y || int(mode)<2 || int(mode)>int(Mode::Studio)) return 2;
        id<MTLDevice> device=MTLCreateSystemDefaultDevice();
        Renderer *r=[[Renderer alloc] initWithDevice:device shader:@"Source/Ink.metal"];
        if(mode==Mode::Studio){
            int tank=7;
            if(const char *s=getenv("BLOOM_HABITAT"))tank=atoi(s);
            if(tank<0||tank>=aquarium::habitatCount)return 2;
            auto plan=getenv("BLOOM_EMPTY")?aquarium::emptyPlan(tank):aquarium::recommended(tank);
            if(const char *s=getenv("BLOOM_STOCK"))if(!aquarium::decode(s,plan))return 2;
            r.studioPlan=plan;
        }
        if(isAquarium(mode)){
            AquaOptions options;
            if(const char *value=getenv("BLOOM_AROWANA"))options.strain=std::clamp(atoi(value),0,2);
            options.setClose(mode,getenv("BLOOM_SHRIMP")!=nullptr);
            r.aquarium=options;
            AquaCue cue;
            if(getenv("BLOOM_DISPLAY"))cue.trigger(mode,true,0.);
            if(const char *stamp=getenv("BLOOM_TAP"))cue.trigger(mode,false,atof(stamp));
            r.aquariumCue=cue;
        }
        if(const char *value=getenv("BLOOM_DRAGON"))r.dragonPanel=atoi(value);
        if(const char *value=getenv("BLOOM_DENSITY"))[r setDensity:atoi(value) forMode:mode];
        if(const char *value=getenv("BLOOM_ORBIT_COLUMNS"))[r setOrbitDensity:atoi(value)];
        if(const char *value=getenv("BLOOM_INK_COLUMNS")) r.inkColumns=atoi(value);
        if(const char *value=getenv("BLOOM_SWELL")) r.wavePercent=atoi(value);
        if(const char *value=getenv("BLOOM_SUNRISE_EV")) r.sunriseEV=atof(value);
        if(!r||w<1||h<1) return 3;
        MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                                                                                 width:w height:h mipmapped:NO];
        d.usage=MTLTextureUsageRenderTarget; d.storageMode=MTLStorageModeShared;
        id<MTLTexture> target=[device newTextureWithDescriptor:d];
        CGColorSpaceRef rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef ctx=CGBitmapContextCreate(NULL,cw,ch,8,cw*4,rgb,kCGBitmapByteOrder32Little|kCGImageAlphaPremultipliedFirst);
        CGColorSpaceRelease(rgb);
        if (!ctx) return 4;
        BOOL gif=[url.pathExtension.lowercaseString isEqual:@"gif"];
        bool stages=getenv("BLOOM_STAGES")!=nullptr;
        bool tour=stages && mode==Mode::Starry;
        int count=gif?(isPainting(mode)?162:(mode==Mode::BlackHole?orbitSeconds*10:82)):1;
        if(gif && mode==Mode::BlackHole && getenv("BLOOM_LENS"))count=stages?400:int(lens::duration*10);
        if(gif && isPaper(mode))count=int(scenePeriod(mode)*10);
        if(gif && tour)count=int(ninth::duration*10);
        CGImageDestinationRef dest=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,gif?CFSTR("com.compuserve.gif"):CFSTR("public.png"),count,NULL);
        if(!dest) return 5;
        NSDictionary *props=@{(id)kCGImagePropertyGIFDictionary:@{(id)kCGImagePropertyGIFLoopCount:@0}};
        if(gif) CGImageDestinationSetProperties(dest,(__bridge CFDictionaryRef)props);
        NSDictionary *frame=@{(id)kCGImagePropertyGIFDictionary:@{(id)kCGImagePropertyGIFDelayTime:@0.10}};
        // Optional deterministic transition rehearsal. This never requests
        // a real lock, records the desktop or imitates system controls.
        Playback clock;
        for(int i=0;i<count;i++) @autoreleasepool {
            float seconds=time+i*.1f;
            if(mode==Mode::Inkwell && stages){
                auto f=ink::rehearsal(seconds,getenv("BLOOM_PARTIAL")?41.:84.);
                r.inkFrame=f;seconds=f.pen;
            }else if(mode==Mode::BlackHole && getenv("BLOOM_LENS")){
                Atmosphere look;
                look.trip=stages?lens::rehearsal(seconds):lens::orbit(seconds);
                r.atmosphere=look;
            }else if(tour){
                auto event=ninth::sample(fmod(double(seconds),ninth::duration));
                r.visitor=event;
                seconds=event.sky;
            }else if(stages && mode==Mode::Sunrise){
                r.morning=harbour::rehearsal(fmod(double(seconds),wavePeriod));
            }else if(stages) {
                if(i==20) clock.present(Stage::Idle,seconds);
                if(i==65) clock.present(Stage::Locked,seconds);
                if(i==88) clock.wake(seconds);
                if(i==118) clock.present(Stage::Desktop,seconds);
                auto frame=clock.frame(seconds,scenePeriod(mode));
                seconds=frame.seconds;
                r.atmosphere=frame.look;
            }
            if(![r renderTo:target drawable:nil time:seconds mode:mode brightness:1]) return 6;
            [target getBytes:CGBitmapContextGetData(ctx) bytesPerRow:cw*4 fromRegion:MTLRegionMake2D(x,y,cw,ch) mipmapLevel:0];
            CGImageRef image=CGBitmapContextCreateImage(ctx);
            NSDictionary *timing=frame;
            if(gif && !tour && isPainting(mode) && !isPaper(mode) && i==count-1)
                timing=@{(id)kCGImagePropertyGIFDictionary:@{(id)kCGImagePropertyGIFDelayTime:@0.08}};
            CGImageDestinationAddImage(dest,image,gif?(__bridge CFDictionaryRef)timing:NULL);
            CGImageRelease(image);
        }
        BOOL ok=CGImageDestinationFinalize(dest);
        CFRelease(dest); CGContextRelease(ctx);
        return ok?0:7;
    }
}
