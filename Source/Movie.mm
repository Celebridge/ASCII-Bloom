// Offline H.264 export from exactly the same renderer used by the display.
// Only the scene is rendered. No screen, desktop, microphone or UI capture.
#import "Renderer.h"
#import <AVFoundation/AVFoundation.h>
#import <QuartzCore/QuartzCore.h>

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
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];
    desc.storageMode=MTLStorageModeShared;desc.usage=MTLTextureUsageRenderTarget;
    // 240 frames to the reference, then 148 frames spanning the remaining
    // 6.18034 s. Frame 240 lands at precisely 10 s. The end is exclusive.
    constexpr int cut=240, count=388;
    for(int i=0;i<count;i++) @autoreleasepool {
        double stamp=i<cut?waveKeySecond*i/cut:waveKeySecond+(wavePeriod-waveKeySecond)*(i-cut)/(count-cut);
        double until=CACurrentMediaTime()+10;
        while(!input.readyForMoreMediaData){
            if(writer.status==AVAssetWriterStatusFailed || CACurrentMediaTime()>until){ NSLog(@"%@",writer.error);return 7;}
            [NSThread sleepForTimeInterval:.003];
        }
        CVPixelBufferRef pixels=nullptr;
        if(CVPixelBufferPoolCreatePixelBuffer(nullptr,bridge.pixelBufferPool,&pixels)!=kCVReturnSuccess)return 8;
        auto texture=[device newTextureWithDescriptor:desc iosurface:CVPixelBufferGetIOSurface(pixels) plane:0];
        BOOL rendered=[renderer renderTo:texture drawable:nil time:stamp mode:mode brightness:1];
        BOOL accepted=rendered && [bridge appendPixelBuffer:pixels withPresentationTime:CMTimeMakeWithSeconds(stamp,1000000)];
        CVPixelBufferRelease(pixels);
        if(!accepted){NSLog(@"%@",writer.error);return 9;}
    }
    [writer endSessionAtSourceTime:CMTimeMakeWithSeconds(wavePeriod,1000000)];
    [input markAsFinished];
    auto done=dispatch_semaphore_create(0);
    [writer finishWritingWithCompletionHandler:^{ dispatch_semaphore_signal(done); }];
    if(dispatch_semaphore_wait(done,dispatch_time(DISPATCH_TIME_NOW,30*NSEC_PER_SEC)))return 10;
    if(writer.status!=AVAssetWriterStatusCompleted){NSLog(@"%@",writer.error);return 11;}
    printf("%d frames. %d x %d. Reference at 10.000000 s, end %.9f s\n",count,w,h,wavePeriod);
    return 0;
}
int main(int argc,char **argv) {
    @autoreleasepool {
        if(argc!=4 && argc!=5)return 2;
        Mode mode=argc==5 ? Mode(atoi(argv[4])) : Mode::Kanagawa;
        if(!isPainting(mode))return 2;
        int w=atoi(argv[2]),h=atoi(argv[3]);
        if(w<64 || h<64 || w>4096 || h>4096 || w%2 || h%2)return 2;
        return writeMovie([NSURL fileURLWithPath:@(argv[1])],w,h,mode);
    }
}
