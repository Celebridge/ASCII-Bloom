#import "Renderer.h"
#import <CoreText/CoreText.h>
#include "Scene.hpp"

struct Settings { float width, mode, brightness, spare; };

static id<MTLTexture> makeAtlas(id<MTLDevice> device, id<MTLCommandQueue> queue) {
    constexpr int cell=64, width=cell*16, height=cell*6;
    std::vector<uint8_t> bytes(width*height);
    CGColorSpaceRef gray=CGColorSpaceCreateDeviceGray();
    CGContextRef cg=CGBitmapContextCreate(bytes.data(),width,height,8,width,gray,kCGImageAlphaNone);
    CGColorSpaceRelease(gray);
    CTFontRef font=CTFontCreateWithName(CFSTR("Menlo-Bold"),40,nullptr);
    CGContextSetGrayFillColor(cg,1,1);
    CGContextSetShouldAntialias(cg,true);
    CGContextSetShouldSmoothFonts(cg,false);
    CGContextSetTextMatrix(cg,CGAffineTransformIdentity);
    for (int index=0;index<95;index++) {
        UniChar character=index+32;
        CGGlyph glyph=0;
        CTFontGetGlyphsForCharacters(font,&character,&glyph,1);
        CGPoint pt = CGPointMake((index%16)*cell+20,height-(index/16)*cell-46);
        CTFontDrawGlyphs(font,&glyph,&pt,1,cg);
    }
    CFRelease(font); CGContextRelease(cg);
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm
                                     width:width height:height mipmapped:YES];
    desc.usage=MTLTextureUsageShaderRead;
    id<MTLTexture> texture=[device newTextureWithDescriptor:desc];
    [texture replaceRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0
                 withBytes:bytes.data() bytesPerRow:width];
    id<MTLCommandBuffer> buffer=[queue commandBuffer];
    id<MTLBlitCommandEncoder> enc=[buffer blitCommandEncoder];
    [enc generateMipmapsForTexture:texture];
    [enc endEncoding]; [buffer commit];
    return texture;
}

@implementation Renderer {
    Scene _scene;
    ninth::Layer _lamp;
    id<MTLCommandQueue> _queue;
    id<MTLDevice> _device;
    id<MTLTexture> _atlas;
    id<MTLRenderPipelineState> _back, _type;
    id<MTLBuffer> _buffers[3];
    dispatch_semaphore_t _freeFrames;
    NSUInteger _draws;
}
- (instancetype)initWithDevice:(id<MTLDevice>)device shader:(NSString *)path {
    if (!(self=[super init])) return nil;
    _device=device; _wavePercent=defaultWavePercent; _visitor=ninth::Phase{};
    NSString *scan=[[path stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"DP130155.jpg"];
    if([path isEqual:@"Source/Ink.metal"])scan=@"Assets/Kanagawa/DP130155.jpg";
    _scene.setWaveSource(scan.fileSystemRepresentation);
    NSString *night=[path isEqual:@"Source/Ink.metal"] ? @"Assets/Starry/StarryNight.jpg" :
        [[path stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"StarryNight.jpg"];
    _scene.setStarrySource(night.fileSystemRepresentation);
    if (!_device) { NSLog(@"No Metal device"); return nil; }
    _queue=[_device newCommandQueue];
    _freeFrames=dispatch_semaphore_create(3);
    NSError *error=nil;
    NSString *source=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:&error];
    if (!source) { NSLog(@"%@",error); return nil; }
    id<MTLLibrary> lib=[_device newLibraryWithSource:source options:nil error:&error];
    if (!lib) { NSLog(@"%@",error); return nil; }
    MTLRenderPipelineDescriptor *pipeline=[MTLRenderPipelineDescriptor new];
    pipeline.vertexFunction=[lib newFunctionWithName:@"background"];
    pipeline.fragmentFunction=[lib newFunctionWithName:@"wash"];
    MTLRenderPipelineColorAttachmentDescriptor *color=pipeline.colorAttachments[0];
    color.pixelFormat=MTLPixelFormatBGRA8Unorm;
    _back=[device newRenderPipelineStateWithDescriptor:pipeline error:&error];
    if (!_back) { NSLog(@"%@",error); return nil; }
    pipeline.vertexFunction=[lib newFunctionWithName:@"glyphVertex"];
    pipeline.fragmentFunction=[lib newFunctionWithName:@"letter"];
    color.blendingEnabled=YES;
    color.sourceRGBBlendFactor=MTLBlendFactorOne;
    color.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
    color.sourceAlphaBlendFactor=MTLBlendFactorZero;
    color.destinationAlphaBlendFactor=MTLBlendFactorOne;
    _type=[device newRenderPipelineStateWithDescriptor:pipeline error:&error];
    if (!_type) { NSLog(@"%@",error); return nil; }
    _atlas=makeAtlas(device,_queue);
    if (!_atlas) return nil;
    return self;
}
- (BOOL)renderTo:(id<MTLTexture>)target drawable:(id<CAMetalDrawable>)drawable
            time:(float)time mode:(Mode)mode brightness:(float)brightness {
    if (!target || dispatch_semaphore_wait(_freeFrames,DISPATCH_TIME_NOW)) return NO;
    Settings settings={1080.f*target.width/target.height,float(mode),brightness,0.f};
    if(mode==Mode::Kanagawa) _scene.setWavePercent(int(_wavePercent));
    const auto &unlit=_scene.draw(settings.width,time,mode,_atmosphere);
    auto current=_visitor;
    current.sky=time;
    const auto &letters=mode==Mode::Starry?_lamp.draw(unlit,current):unlit;
    if(letters.empty()){ dispatch_semaphore_signal(_freeFrames); return NO; }
    size_t bytes=letters.size()*sizeof(Glyph);
    NSUInteger index=_draws%3;
    if (_buffers[index].length<bytes)
        _buffers[index]=[_device newBufferWithLength:bytes+65536 options:MTLResourceStorageModeShared];
    if (!_buffers[index]) { dispatch_semaphore_signal(_freeFrames); return NO; }
    memcpy(_buffers[index].contents,letters.data(),bytes);
    MTLRenderPassDescriptor *pass=[MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture=target;
    pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
    pass.colorAttachments[0].storeAction=MTLStoreActionStore;
    id<MTLCommandBuffer> cmd=[_queue commandBuffer];
    id<MTLRenderCommandEncoder> enc=[cmd renderCommandEncoderWithDescriptor:pass];
    if (!enc) { dispatch_semaphore_signal(_freeFrames); return NO; }
    [enc setVertexBytes:&settings length:sizeof(settings) atIndex:0];
    [enc setFragmentBytes:&settings length:sizeof(settings) atIndex:0];
    [enc setRenderPipelineState:_back];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [enc setRenderPipelineState:_type];
    [enc setVertexBuffer:_buffers[index] offset:0 atIndex:1];
    [enc setFragmentTexture:_atlas atIndex:0];
    [enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:letters.size()];
    [enc endEncoding];
    if(drawable) [cmd presentDrawable:drawable];
    dispatch_semaphore_t sem=_freeFrames;
    [cmd addCompletedHandler:^(id<MTLCommandBuffer> completed) {
        if(completed.error) NSLog(@"%@",completed.error);
        dispatch_semaphore_signal(sem);
    }];
    [cmd commit]; _draws++;
    if(!drawable) { [cmd waitUntilCompleted]; return !cmd.error; }
    return YES;
}
@end
