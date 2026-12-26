// Draw the five native scenes into one contact sheet. No screen capture.
#import "Renderer.h"
#import <ImageIO/ImageIO.h>
#include <vector>
#include <cstdio>

int main(int argc,char **argv){@autoreleasepool{
    if(argc!=2)return 1;
    auto device=MTLCreateSystemDefaultDevice();
    Renderer *r=[[Renderer alloc]initWithDevice:device shader:@"Source/Ink.metal"];
    if(!r)return 2;
    const int width=1936,height=905;
    std::vector<uint32_t> out(width*height,0xff111418);
    struct Shot {Mode mode;int x,y,w,h;double time;bool cue;};
    const Shot frames[]={
        {Mode::Haoliang,0,0,965,543,.5,false},
        {Mode::Arowana,971,0,965,543,.35,false},
        {Mode::Amber,0,549,641,356,3.8,true},
        {Mode::Creek,647,549,642,356,3.8,true},
        {Mode::Garden,1295,549,641,356,1.3,false}
    };
    for(auto shot:frames)@autoreleasepool{
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
            width:shot.w height:shot.h mipmapped:NO];
        d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageRenderTarget;
        auto texture=[device newTextureWithDescriptor:d];
        AquaCue cue;
        if(shot.cue)cue.trigger(shot.mode,true,.5);
        r.aquariumCue=cue;r.aquariumTime=shot.time;
        if(![r renderTo:texture drawable:nil time:shot.time mode:shot.mode brightness:1])return 3;
        [texture getBytes:out.data()+shot.y*width+shot.x bytesPerRow:4*width
               fromRegion:MTLRegionMake2D(0,0,shot.w,shot.h) mipmapLevel:0];
    }
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto cg=CGBitmapContextCreate(out.data(),width,height,8,4*width,space,
        kCGBitmapByteOrder32Little|kCGImageAlphaNoneSkipFirst);
    CGColorSpaceRelease(space);if(!cg)return 4;
    auto photo=CGBitmapContextCreateImage(cg);
    NSURL *url=[NSURL fileURLWithPath:@(argv[1])];
    auto dest=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.jpeg"),1,nullptr);
    if(!dest||!photo)return 5;
    NSDictionary *opts=@{(id)kCGImageDestinationLossyCompressionQuality:@.95};
    CGImageDestinationAddImage(dest,photo,(__bridge CFDictionaryRef)opts);
    bool ok=CGImageDestinationFinalize(dest);
    CFRelease(dest);CGImageRelease(photo);CGContextRelease(cg);
    return ok?0:6;
}}
