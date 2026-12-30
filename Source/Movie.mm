// Offline H.264 export from exactly the same renderer used by the display.
// Only the scene is rendered. No screen, desktop, microphone or UI capture.
#import "Renderer.h"
#include "Catalog.hpp"
#import <AVFoundation/AVFoundation.h>
#import <QuartzCore/QuartzCore.h>

// Short, silent gallery. Each shot is sampled directly from a wallpaper;
// the app and extension never load videos or these editing instructions.
struct GalleryShot {
    Mode scene;
    int seconds;
    double start;
    int variety=0;
    bool detail=false,display=false;
};
static constexpr GalleryShot reel[]={
    {Mode::Haoliang,7,.1}, {Mode::Amber,7,0.,0,false,true},
    {Mode::Amber,4,1.2,0,true}, {Mode::Creek,7,0.,0,false,true},
    {Mode::Garden,7,.1}, {Mode::Garden,3,1.6,0,true},
    {Mode::Arowana,5,.05,0}, {Mode::Arowana,5,9.2,1}, {Mode::Arowana,6,19.4,2}
};

static constexpr GalleryShot tour[]={
    // 75 seconds, all 17 settings. Stay at Spring Grove for a second
    // shot so the single fish and the community share one landscape.
    {Mode::Studio,7,16.5,20},{Mode::Studio,4,7.2,21},{Mode::Studio,4,.5,7},
    {Mode::Studio,4,1.,8},{Mode::Studio,4,3.,9},
    {Mode::Studio,4,1.4,10},{Mode::Studio,4,1.1,11},{Mode::Studio,4,5.1,13},
    {Mode::Studio,4,4.5,6},{Mode::Studio,4,2.7,0},{Mode::Studio,4,1.5,1},
    {Mode::Studio,4,1.5,2},{Mode::Studio,4,.7,5},{Mode::Studio,4,12.6,3},
    {Mode::Studio,4,1.5,14},{Mode::Studio,4,2.5,15},
    {Mode::Studio,4,3.1,16},{Mode::Studio,4,2.7,4}
};
static int writeMovie(NSURL *url,int w,int h,Mode mode) {
    NSError *error=nil;
    if([NSFileManager.defaultManager fileExistsAtPath:url.path]){
        fprintf(stderr,"Choose a new movie path.\n"); return 2;
    }
    AVAssetWriter *writer=[[AVAssetWriter alloc] initWithURL:url fileType:AVFileTypeMPEG4 error:&error];
    if(!writer){NSLog(@"%@",error);return 3;}
    writer.shouldOptimizeForNetworkUse=YES;
    writer.movieTimeScale=1000000;
    NSDictionary *settings=@{AVVideoCodecKey:AVVideoCodecTypeH264, AVVideoWidthKey:@(w), AVVideoHeightKey:@(h),
        AVVideoColorPropertiesKey:@{AVVideoColorPrimariesKey:AVVideoColorPrimaries_ITU_R_709_2,
            AVVideoTransferFunctionKey:AVVideoTransferFunction_ITU_R_709_2,AVVideoYCbCrMatrixKey:AVVideoYCbCrMatrix_ITU_R_709_2},
        AVVideoCompressionPropertiesKey:@{AVVideoAverageBitRateKey:@(w*h*8),AVVideoExpectedSourceFrameRateKey:@24,
            AVVideoMaxKeyFrameIntervalKey:@48,AVVideoAllowFrameReorderingKey:@NO, AVVideoProfileLevelKey:AVVideoProfileLevelH264HighAutoLevel}};
    AVAssetWriterInput *input=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:settings];
    input.mediaTimeScale=1000000; input.expectsMediaDataInRealTime=NO;
    NSDictionary *attrs=@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
        (id)kCVPixelBufferWidthKey:@(w), (id)kCVPixelBufferHeightKey:@(h),
        (id)kCVPixelBufferIOSurfacePropertiesKey:@{},(id)kCVPixelBufferMetalCompatibilityKey:@YES};
    auto bridge=[AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:input sourcePixelBufferAttributes:attrs];
    if(![writer canAddInput:input])return 4;
    [writer addInput:input];
    if(![writer startWriting]){NSLog(@"%@",writer.error);return 5;}
    [writer startSessionAtSourceTime:kCMTimeZero];
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    Renderer *renderer=[[Renderer alloc] initWithDevice:device shader:@"Source/Ink.metal"];
        if(const char *value=getenv("BLOOM_SWELL")) renderer.wavePercent=atoi(value);
    if(!renderer)return 6;
    if(const char *value=getenv("BLOOM_DENSITY"))[renderer setDensity:atoi(value) forMode:mode];
    if(const char *value=getenv("BLOOM_DRAGON"))renderer.dragonPanel=atoi(value);
    if(const char *value=getenv("BLOOM_ORBIT_COLUMNS"))[renderer setOrbitDensity:atoi(value)];
    if(const char *value=getenv("BLOOM_SUNRISE_EV")) renderer.sunriseEV=atof(value);
    bool sunriseDemo=mode==Mode::Sunrise && getenv("BLOOM_STAGES");
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];
    desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageRenderTarget;
    // 240 frames to the reference, then 148 frames spanning the remaining
    // 6.18034 s. Frame 240 lands at precisely 10 s. The end is exclusive.
    bool lensDemo=mode==Mode::BlackHole && getenv("BLOOM_STAGES");
    bool discOnly=mode==Mode::BlackHole && getenv("BLOOM_DISC_ONLY");
    double end=mode==Mode::BlackHole?(discOnly?orbitSeconds:lensDemo?40.:lens::duration):wavePeriod;
    int cut=240, count=mode==Mode::BlackHole?int(end*24):388;
    if(isPaper(mode)||isNocturne(mode)){end=scenePeriod(mode);count=int(end*24);}
    if(mode==Mode::Inkwell){end=getenv("BLOOM_STAGES")?12.:88.;count=int(end*24);}
    const bool showStudio=mode==Mode::Studio && getenv("BLOOM_STUDIO_REEL");
    const bool gallery=showStudio || (isAquarium(mode) && getenv("BLOOM_AQUARIUM_REEL"));
    const auto firstShot=showStudio?std::begin(tour):std::begin(reel);
    const auto endShot=showStudio?std::end(tour):std::end(reel);
    if(mode==Mode::Studio && !gallery){
        const int h=getenv("BLOOM_HABITAT") ? atoi(getenv("BLOOM_HABITAT")) : 7;
        if(h<0||h>=aquarium::habitatCount)return 2;
        auto design=getenv("BLOOM_EMPTY")?aquarium::emptyPlan(h):aquarium::recommended(h);
        if(const char *s=getenv("BLOOM_STOCK"))if(!aquarium::decode(s,design))return 2;
        renderer.studioPlan=design;
    }
    if(isAquarium(mode)){
        end=gallery?0.:30.;
        if(gallery)for(auto shot=firstShot;shot!=endShot;++shot)end+=shot->seconds;
        count=int(end*24);
        AquaOptions o;
        if(const char* value=getenv("BLOOM_AROWANA"))o.strain=std::clamp(atoi(value),0,2);
        o.setClose(mode,getenv("BLOOM_SHRIMP")!=nullptr);
        renderer.aquarium=o;
        AquaCue cue;
        if(getenv("BLOOM_DISPLAY"))cue.trigger(mode,true,0.);
        if(const char *s=getenv("BLOOM_TAP"))cue.trigger(mode,false,atof(s));
        renderer.aquariumCue=cue;
    }
    for(int i=0;i<count;i++) @autoreleasepool {
        double stamp=(mode==Mode::BlackHole||mode==Mode::Inkwell||isPaper(mode)||isAquarium(mode)||isNocturne(mode))?i/24.:i<cut?waveKeySecond*i/cut:waveKeySecond+(wavePeriod-waveKeySecond)*(i-cut)/(count-cut);
        double until=CACurrentMediaTime()+10;
        while(!input.readyForMoreMediaData){
            if(writer.status==AVAssetWriterStatusFailed || CACurrentMediaTime()>until){ NSLog(@"%@",writer.error);return 7;}
            [NSThread sleepForTimeInterval:.003];
        }
        CVPixelBufferRef pixels=nullptr;
        if(CVPixelBufferPoolCreatePixelBuffer(nullptr,bridge.pixelBufferPool,&pixels)!=kCVReturnSuccess)return 8;
        auto texture=[device newTextureWithDescriptor:desc iosurface:CVPixelBufferGetIOSurface(pixels) plane:0];
        if(mode==Mode::BlackHole && !discOnly){
            Atmosphere look;
            if(lensDemo){
                static Playback transport;
                transport.present(stamp>=1 && stamp<19?Stage::Locked:Stage::Desktop,stamp);
                if(i==360)transport.wake(stamp);
                look=transport.frame(stamp).look;
            }
            look.trip=lensDemo?lens::rehearsal(stamp):lens::orbit(stamp);
            renderer.atmosphere=look;
        }
        if(sunriseDemo)renderer.morning=harbour::rehearsal(stamp);
        double pen=stamp;
        if(mode==Mode::Inkwell){
            auto f=getenv("BLOOM_STAGES")?ink::rehearsal(stamp,getenv("BLOOM_PARTIAL")?41.:84.):ink::Frame{float(std::min(stamp,84.)),0,float(stamp),0};
            renderer.inkFrame=f;pen=f.pen;
        }
        float brightness=1;
        if(gallery){
            double elapsed=stamp;
            for(auto position=firstShot;position!=endShot;++position){
                const auto& shot=*position;
                if(elapsed>=shot.seconds){elapsed-=shot.seconds;continue;}
                mode=shot.scene;
                pen=shot.start+elapsed;
                if(showStudio)renderer.studioPlan=aquarium::recommended(shot.variety);
                AquaOptions o;o.strain=showStudio?0:shot.variety;o.setClose(mode,shot.detail);
                renderer.aquarium=o;
                AquaCue cue;if(shot.display)cue.trigger(mode,true,.46);
                renderer.aquariumCue=cue;
                const double u=std::clamp(std::min(elapsed,shot.seconds-elapsed)/.32,0.,1.);
                brightness=u*u*(3-2*u);
                break;
            }
        }
        if(isAquarium(mode))renderer.aquariumTime=pen;
        BOOL rendered=[renderer renderTo:texture drawable:nil time:pen mode:mode brightness:brightness];
        BOOL accepted=rendered && [bridge appendPixelBuffer:pixels withPresentationTime:CMTimeMakeWithSeconds(stamp,1000000)];
        CVPixelBufferRelease(pixels);
        if(!accepted){NSLog(@"%@",writer.error);return 9;}
    }
    [writer endSessionAtSourceTime:CMTimeMakeWithSeconds(end,1000000)];
    [input markAsFinished];
    auto done=dispatch_semaphore_create(0);
    [writer finishWritingWithCompletionHandler:^{ dispatch_semaphore_signal(done); }];
    if(dispatch_semaphore_wait(done,dispatch_time(DISPATCH_TIME_NOW,30*NSEC_PER_SEC)))return 10;
    if(writer.status!=AVAssetWriterStatusCompleted){NSLog(@"%@",writer.error);return 11;}
    printf("%d frames. %d x %d. end %.9f s\n",count,w,h,end);
    return 0;
}
int main(int argc,char **argv) {
    @autoreleasepool {
        if(argc!=4 && argc!=5)return 2;
        Mode mode=argc==5 ? Mode(atoi(argv[4])) : Mode::Kanagawa;
        if(!inLibrary(mode))return 2;
        int w=atoi(argv[2]),h=atoi(argv[3]);
        if(w<64 || h<64 || w>4096 || h>4096 || w%2 || h%2)return 2;
        return writeMovie([NSURL fileURLWithPath:@(argv[1])],w,h,mode);
    }
}
