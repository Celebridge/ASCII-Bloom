// Shared by the handscroll and the crane. Defer all resource allocation
// until one of them is requested. The controller, picker and desktop can
// each have a different grid, selection and playback clock.
#include "Scroll.hpp"
struct PaperFrame {
    float time,phase,aspect,quiet,wake,progress,lift;
    uint32_t panel;
};
static_assert(sizeof(PaperFrame)==32);
@interface PaperState : NSObject
- (instancetype)initWithDevice:(id<MTLDevice>)device root:(NSString *)root;
- (void)discardTextures;
#ifdef BLOOM_PAPER_TEST
- (id<MTLTexture>)testCells;
#endif
- (BOOL)encode:(id<MTLCommandBuffer>)cmd target:(id<MTLTexture>)target atlas:(id<MTLTexture>)atlas
          mode:(Mode)mode level:(int)level panel:(int)panel time:(float)time brightness:(float)light look:(Atmosphere)look;
@end

@implementation PaperState {
    id<MTLDevice> _device;
    NSString *_root;
    id<MTLComputePipelineState> _dragons,_crane;
    id<MTLRenderPipelineState> _letters;
    id<MTLTexture> _pigment,_cells;
    int _selection;
}
- (instancetype)initWithDevice:(id<MTLDevice>)device root:(NSString *)root {
    if(!(self=[super init]))return nil;
    _device=device;_root=root;
    return self;
}
#ifdef BLOOM_PAPER_TEST
- (id<MTLTexture>)testCells { return _cells; }
#endif
- (void)discardTextures {
    _pigment=nil;_cells=nil;
}
- (BOOL)prepare:(Mode)mode {
    if(mode==Mode::Crane ? (_crane!=nil) : (_dragons!=nil))return YES;
    NSError *err=nil;
    auto read=[&](NSString *name){
        return [NSString stringWithContentsOfFile:[_root stringByAppendingPathComponent:name]
                                          encoding:NSUTF8StringEncoding error:&err];
    };
    NSString *common=read(@"Paper.metal");
    NSString *kernel=read(mode==Mode::Crane?@"Crane.metal":@"Dragons.metal");
    if(!common || !kernel){NSLog(@"Paper source: %@",err);return NO;}
    id<MTLLibrary> lib=[_device newLibraryWithSource:[common stringByAppendingString:kernel] options:nil error:&err];
    if(!lib){NSLog(@"Paper library: %@",err);return NO;}
    if(!_letters){
        MTLRenderPipelineDescriptor *pipeline=[MTLRenderPipelineDescriptor new];
        pipeline.vertexFunction=[lib newFunctionWithName:@"paperVertex"];
        pipeline.fragmentFunction=[lib newFunctionWithName:@"paperLetter"];
        pipeline.colorAttachments[0].pixelFormat=MTLPixelFormatBGRA8Unorm;
        _letters=[_device newRenderPipelineStateWithDescriptor:pipeline error:&err];
        if(!_letters){NSLog(@"Paper type: %@",err);return NO;}
    }
    auto function=[lib newFunctionWithName:mode==Mode::Crane?@"craneCells":@"dragonCells"];
    if(!function)return NO;
    auto state=[_device newComputePipelineStateWithFunction:function error:&err];
    if(!state){NSLog(@"Paper cells: %@",err);return NO;}
    if(mode==Mode::Crane)_crane=state;
    else _dragons=state;
    return YES;
}
- (BOOL)loadPanel:(int)number command:(id<MTLCommandBuffer>)cmd {
    if(_pigment && _selection==number)return YES;
    NSString *path=[_root isEqual:@"Source"]?@"build/Dragons.scroll":[_root stringByAppendingPathComponent:@"Dragons.scroll"];
    NSData *map=[NSData dataWithContentsOfFile:path options:NSDataReadingMappedAlways error:nil];
    if(map.length!=scroll::bytes*dragonCount)return NO;
    auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm
        width:scroll::width height:scroll::height mipmapped:YES];
    d.usage=MTLTextureUsageShaderRead;
    auto layer=[_device newTextureWithDescriptor:d];
    if(!layer)return NO;
    [layer replaceRegion:MTLRegionMake2D(0,0,scroll::width,scroll::height) mipmapLevel:0
        withBytes:(const uint8_t *)map.bytes+(number-1)*scroll::bytes bytesPerRow:scroll::width];
    auto blit=[cmd blitCommandEncoder];
    if(!blit)return NO;
    [blit generateMipmapsForTexture:layer];[blit endEncoding];
    _selection=number;_pigment=layer;
    return YES;
}
- (BOOL)encode:(id<MTLCommandBuffer>)cmd target:(id<MTLTexture>)target atlas:(id<MTLTexture>)atlas
          mode:(Mode)mode level:(int)level panel:(int)panel time:(float)time brightness:(float)light look:(Atmosphere)look {
    if(![self prepare:mode])return NO;
    const float aspect=float(target.width)/target.height;
    const unsigned standard=576+144*level;
    const unsigned h=unsigned(roundf(standard*.35f));
    const unsigned w=std::clamp(unsigned(roundf(standard*aspect*9/16)),32u,4096u);
    if(!_cells || _cells.width!=w || _cells.height!=h){
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];
        d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;
#ifdef BLOOM_PAPER_TEST
        d.storageMode=MTLStorageModeShared;
#else
        d.storageMode=MTLStorageModePrivate;
#endif
        _cells=[_device newTextureWithDescriptor:d];
        if(!_cells)return NO;
    }
    panel=scroll::select(panel);
    if(mode==Mode::Dragons && ![self loadPanel:panel command:cmd])return NO;
    const float period=scenePeriod(mode);
    time=fmodf(time,period);
    if(time<0)time+=period;
    const PaperFrame frame={time,time/period,aspect,look.quiet,look.wake,look.progress,look.lift,unsigned(panel)};
    auto ce=[cmd computeCommandEncoder];
    if(!ce)return NO;
    [ce setComputePipelineState:mode==Mode::Crane?_crane:_dragons];
    [ce setTexture:_cells atIndex:0];
    if(mode==Mode::Dragons)[ce setTexture:_pigment atIndex:1];
    [ce setBytes:&frame length:sizeof(frame) atIndex:0];
    [ce dispatchThreadgroups:MTLSizeMake((w+15)/16,(h+15)/16,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
    [ce endEncoding];

    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture=target;
    pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
    pass.colorAttachments[0].storeAction=MTLStoreActionStore;
    auto enc=[cmd renderCommandEncoderWithDescriptor:pass];
    if(!enc)return NO;
    simd_float2 ink={light,std::max(0.f,log2f(64.f*h*.61f/target.height)-.21f)};
    [enc setRenderPipelineState:_letters];
    [enc setFragmentTexture:atlas atIndex:0];
    [enc setFragmentTexture:_cells atIndex:1];
    [enc setFragmentBytes:&ink length:sizeof(ink) atIndex:0];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [enc endEncoding];
    return YES;
}
@end
