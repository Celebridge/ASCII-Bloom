#import "Renderer.h"
#import <compression.h>
#import <CoreText/CoreText.h>
#include "Scene.hpp"
#include "InkButterfly.hpp"
#include "Paper.inc"
#include "Nocturne.inc"
#include "Aquarium.inc"

struct Settings { float width, mode, brightness, spare; };
// Keep the scalar layout in sync with Grid in Ink.metal.
struct Grid {
    uint32_t columns, rows, windowX, windowY, windowW, windowH;
    float mip, detailMip, pitch;
};
static_assert(sizeof(Grid)==36);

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
    NSString *_aquaRoot;
    id<MTLRenderPipelineState> _aquaPipeline;
    int _aquaLevel[6];
    std::unique_ptr<AquaState> _aqua;
    aquarium::Pointer _pointer;
    Mode _lastScene;
    PaperState *_paper;
    NSString *_paperRoot;
    int _paperLevel[2];
    NocturneState _nocturne;
    int _nightLevel[4];
    NSString *_inkRoot;
    NSData *_pool;
    id<MTLComputePipelineState> _poolCells, _surge;
    id<MTLTexture> _surface[2],_tracers[2];
    int _surgeStep;
    unsigned _surgeWidth;
    float _surgeCut,_surgeOrigin;
    id<MTLRenderPipelineState> _poolPipeline;
    id<MTLBuffer> _stroke;
    BOOL _strokeHidesButterfly;
    id<MTLTexture> _flow[3], _cells;
    // A slot is reusable only for the same pen instant and brush visibility.
    double _flowStamp[3];
    std::vector<uint8_t> _field;
    ninth::Layer _lamp;
    harbour::Site _site;
    bool _solarClock;
    id<MTLCommandQueue> _queue;
    id<MTLDevice> _device;
    id<MTLTexture> _atlas;
    id<MTLRenderPipelineState> _back, _type, _grid, _waveGrid;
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
    NSString *morning=[path isEqual:@"Source/Ink.metal"] ? @"Assets/Sunrise/Impression.jpg" :
        [[path stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"Impression.jpg"];
    _scene.setSunriseSource(morning.fileSystemRepresentation);
    _morning=harbour::Morning{}; _sunriseEV=harbour::exposureEV;
    // A site is an optional, local build input. Offline exports use explicit
    // times, and never accidentally capture a visit because of today's date.
    if(![path isEqual:@"Source/Ink.metal"]){
        NSString *file=[[path stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"SunriseSite.plist"];
        NSDictionary *site=[NSDictionary dictionaryWithContentsOfURL:[NSURL fileURLWithPath:file] error:nil];
        if([site[@"latitude"] isKindOfClass:NSNumber.class] && [site[@"longitude"] isKindOfClass:NSNumber.class]){
            _site={ [site[@"latitude"] doubleValue], [site[@"longitude"] doubleValue] };
            _solarClock=true;
        }
    }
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
    // Keep the existing renderer for irregular scenes and older shader bundles.
    id<MTLFunction> direct=[lib newFunctionWithName:@"gridLetter"];
    if(direct) {
        color.blendingEnabled=NO;
        pipeline.vertexFunction=[lib newFunctionWithName:@"background"];
        pipeline.fragmentFunction=direct;
        _grid=[device newRenderPipelineStateWithDescriptor:pipeline error:&error];
        id<MTLFunction> wave=[lib newFunctionWithName:@"waveLetter"];
        if(wave){
            pipeline.fragmentFunction=wave;
            _waveGrid=[device newRenderPipelineStateWithDescriptor:pipeline error:&error];
        }
        if(!_grid) NSLog(@"Fixed grid unavailable, using rectangles: %@",error);
    }
    _aquariumTime=NAN;
    _studioPlan=aquarium::recommended(7);
    for(int &v:_aquaLevel)v=1;
    _aquaRoot=[path isEqual:@"Source/Ink.metal"]?@"build/Aquariums":
        [[path stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"Aquariums"];
    id<MTLFunction> aquariumFn=[lib newFunctionWithName:@"aquariumLetter"];
    if(aquariumFn){
        color.blendingEnabled=NO;
        pipeline.vertexFunction=[lib newFunctionWithName:@"background"];
        pipeline.fragmentFunction=aquariumFn;
        _aquaPipeline=[device newRenderPipelineStateWithDescriptor:pipeline error:&error];
        if(!_aquaPipeline){NSLog(@"%@",error);return nil;}
    }
    _inkColumns=864;
    _paperRoot=[path stringByDeletingLastPathComponent];
    _paperLevel[0]=_paperLevel[1]=1;
    for(int &level:_nightLevel)level=1;
    _dragonPanel=defaultDragon;
    _inkRoot=[path isEqual:@"Source/Ink.metal"]?@"Assets/Inkwell":[path stringByDeletingLastPathComponent];
    id<MTLFunction> kernel=[lib newFunctionWithName:@"poolCells"];
    if(kernel){
        _surge=[device newComputePipelineStateWithFunction:[lib newFunctionWithName:@"floodStep"] error:&error];
        if(!_surge){ NSLog(@"%@",error);return nil; }
        _poolCells=[device newComputePipelineStateWithFunction:kernel error:&error];
        pipeline.fragmentFunction=[lib newFunctionWithName:@"poolLetter"];
        _poolPipeline=[device newRenderPipelineStateWithDescriptor:pipeline error:&error];
        if(!_poolCells||!_poolPipeline){ NSLog(@"%@",error);return nil; }
    }
    _atlas=makeAtlas(device,_queue);
    if (!_atlas) return nil;
    return self;
}
// All drawing paths share presentation, back pressure and error
// reporting. Only the off-screen tools wait for a completed frame.
- (BOOL)submit:(id<MTLCommandBuffer>)cmd drawable:(id<CAMetalDrawable>)drawable {
    if(drawable)[cmd presentDrawable:drawable];
    dispatch_semaphore_t sem=_freeFrames;
    [cmd addCompletedHandler:^(id<MTLCommandBuffer> done){
        if(done.error)NSLog(@"ASCII Bloom: %@",done.error);
        dispatch_semaphore_signal(sem);
    }];
    [cmd commit];_draws++;
    if(drawable)return YES;
    [cmd waitUntilCompleted];
#ifdef BLOOM_METRICS
    _lastGPUTime=cmd.GPUEndTime-cmd.GPUStartTime;
#endif
    return !cmd.error;
}
#include "Inkwell.inc"
#ifdef BLOOM_PAPER_TEST
- (id<MTLTexture>)testCells { return [_paper testCells]; }
#endif
#ifdef BLOOM_NIGHT_TEST
- (id<MTLTexture>)testNightCells { return _nocturne.cells; }
- (id<MTLTexture>)testCabinMaterial { return _nocturne.cabin; }
#endif
- (void)setStudioPlan:(aquarium::Plan)plan {
    if(aquarium::valid(plan))_studioPlan=plan;
}
- (void)aquariumPointer:(CGPoint)uv speed:(double)speed { _pointer.set(uv.x,uv.y,speed); }
- (void)leaveAquarium { _pointer={}; }
- (void)setWideDisc:(BOOL)on { _scene.setWideDisc(on); }
- (void)setDensity:(NSInteger)index forMode:(Mode)mode {
    int level=std::clamp<int>(int(index),0,isAquarium(mode)?Density::aquariumLevels-1:Density::levels-1);
    if(isAquarium(mode))_aquaLevel[int(mode)-int(Mode::Amber)]=level;
    else if(isNocturne(mode))_nightLevel[int(mode)-int(Mode::Rain)]=level;
    else if(isPaper(mode))_paperLevel[mode==Mode::Crane]=level;
    else if(mode==Mode::Inkwell)_inkColumns=576+144*level;
    else _scene.density(mode,level);
}
- (void)setOrbitDensity:(int)columns { _scene.setOrbitDensity(columns); }
// Keep the relatively expensive ray and pigment projections. Discard the
// accumulated animation frames on a switch. In-flight commands retain their
// own buffers and textures until Metal has finished reading them.
- (void)enterScene:(Mode)next {
    if(_lastScene==next)return;
    _scene.trim(_lastScene,next);
    if(_lastScene==Mode::Inkwell){
        _pool=nil;_stroke=nil;_cells=nil;
        _surface[0]=_surface[1]=_tracers[0]=_tracers[1]=nil;
        _surgeStep=-1;_surgeWidth=0;
        for(int i=0;i<3;i++){_flow[i]=nil;_flowStamp[i]=0;}
        std::vector<uint8_t>().swap(_field);
    }
    if(_lastScene==Mode::Starry)_lamp=ninth::Layer{};
    if(isAquarium(_lastScene)){
        _aqua.reset();
        if(!_pointer.moved)_pointer={};
    }
    if(isPaper(next) || isAquarium(next) || isNocturne(next) || next==Mode::Inkwell)
        for(int i=0;i<3;i++)_buffers[i]=nil;
    if(isNocturne(_lastScene) && !isNocturne(next))_nocturne.cells=nil;
    if(_lastScene==Mode::Train)_nocturne.cabin=nil;
    if(isPaper(_lastScene))[_paper discardTextures];
    _lastScene=next;
}
- (BOOL)renderTo:(id<MTLTexture>)target drawable:(id<CAMetalDrawable>)drawable
            time:(float)time mode:(Mode)mode brightness:(float)brightness {
    if (!target || dispatch_semaphore_wait(_freeFrames,DISPATCH_TIME_NOW)) return NO;
    [self enterScene:mode];
    if(isNocturne(mode)){
        auto cmd=[_queue commandBuffer];
        int level=_nightLevel[int(mode)-int(Mode::Rain)];
        if(!cmd || !_nocturne.encode(cmd,target,_atlas,_paperRoot,mode,level,time,brightness,_atmosphere)){
            dispatch_semaphore_signal(_freeFrames);
            return NO;
        }
        return [self submit:cmd drawable:drawable];
    }
    if(isAquarium(mode)){
        if(!_aqua)_aqua=std::make_unique<AquaState>();
        const int level=_aquaLevel[int(mode)-int(Mode::Amber)];
        const int columns=Density::aquariumColumns(level);
        auto cmd=[_queue commandBuffer];
        double clock=std::isfinite(_aquariumTime)?_aquariumTime:double(time);
        bool ok=cmd && _aqua->prepare(_aquaRoot,mode,columns,_aquarium,_studioPlan) &&
            _aqua->encode(_device,_aquaPipeline,cmd,target,_atlas,_draws%3,clock,brightness,_atmosphere,
                          _aquarium,_aquariumCue,_pointer);
        if(!ok){dispatch_semaphore_signal(_freeFrames);return NO;}
        _pointer.moved=false;
        return [self submit:cmd drawable:drawable];
    }
    if(isPaper(mode)){
        if(!_paper) _paper=[[PaperState alloc] initWithDevice:_device root:_paperRoot];
        id<MTLCommandBuffer> cmd=[_queue commandBuffer];
        BOOL ok=cmd && [_paper encode:cmd target:target atlas:_atlas
            mode:mode level:_paperLevel[mode==Mode::Crane] panel:int(_dragonPanel)
            time:time brightness:brightness look:_atmosphere];
        if(!ok){dispatch_semaphore_signal(_freeFrames);return NO;}
        return [self submit:cmd drawable:drawable];
    }
    Settings settings={1080.f*target.width/target.height,float(mode),brightness,0.f};
    if(mode==Mode::Inkwell){
        id<MTLCommandBuffer> cmd=[_queue commandBuffer];
        if(!cmd || ![self pool:target command:cmd time:time settings:settings]){
            dispatch_semaphore_signal(_freeFrames);
            return NO;
        }
        return [self submit:cmd drawable:drawable];
    }
    if(mode==Mode::BlackHole) settings.spare=_scene.shadow(settings.width);
    if(mode==Mode::Kanagawa) _scene.setWavePercent(int(_wavePercent));
    if(mode==Mode::Sunrise) {
        // Convert stops to a display gain. Reserve headroom at the bright preset.
        float gain=brightness>1?1+(brightness-1)*.36f:brightness;
        settings.brightness=gain*exp2f(std::clamp(_sunriseEV,-1.f,1.f)/2.2f);
    }
    auto moment=_morning;
    if(mode==Mode::Sunrise && _solarClock){
        double stamp=NSDate.date.timeIntervalSince1970;
        moment=harbour::visit(stamp-harbour::sunrise(_site,stamp));
    }
    if(mode==Mode::Sunrise)moment.mist=_atmosphere.quiet*.52f;
    const auto &unlit=_scene.draw(settings.width,time,mode,_atmosphere,moment);
    if(mode==Mode::Sunrise)settings.spare=float(_scene.sunriseColumns());
    auto current=_visitor;
    current.sky=time;
    const ninth::Layout layout(_scene.rows(mode));
    if(mode==Mode::Starry)settings.spare=1080.f/layout.height;
    const bool starry=mode==Mode::Starry && unlit.size()==layout.count();
    size_t count=unlit.size()+(starry?ninth::windowExtra:0);
    if(unlit.empty()){ dispatch_semaphore_signal(_freeFrames); return NO; }
    size_t bytes=count*sizeof(Glyph);
    NSUInteger index=_draws%3;
    if (_buffers[index].length<bytes)
        _buffers[index]=[_device newBufferWithLength:bytes+65536 options:MTLResourceStorageModeShared];
    if (!_buffers[index]) { dispatch_semaphore_signal(_freeFrames); return NO; }
    if(starry)_lamp.compose(static_cast<Glyph *>(_buffers[index].contents),unlit,current,layout);
    else memcpy(_buffers[index].contents,unlit.data(),bytes);
    MTLRenderPassDescriptor *pass=[MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture=target;
    const bool orbit=mode==Mode::BlackHole;
    pass.colorAttachments[0].loadAction=orbit?MTLLoadActionClear:MTLLoadActionDontCare;
    if(orbit)pass.colorAttachments[0].clearColor=MTLClearColorMake(34./255,33./255,31./255,1);
    pass.colorAttachments[0].storeAction=MTLStoreActionStore;
    id<MTLCommandBuffer> cmd=[_queue commandBuffer];
    id<MTLRenderCommandEncoder> enc=[cmd renderCommandEncoderWithDescriptor:pass];
    if (!enc) { dispatch_semaphore_signal(_freeFrames); return NO; }
    [enc setVertexBytes:&settings length:sizeof(settings) atIndex:0];
    [enc setFragmentBytes:&settings length:sizeof(settings) atIndex:0];
    [enc setFragmentTexture:_atlas atIndex:0];
    const size_t cells=layout.count();
    const bool sunrise=mode==Mode::Sunrise && count==cells && _scene.sunriseColumns()==layout.width;
    auto plate=_scene.waveLayout();
    bool wave=mode==Mode::Kanagawa && plate.cols && count==plate.cols*plate.rows+3*plate.w*plate.h;
    bool direct=(wave?_waveGrid:_grid) && target.width*9==target.height*16 && (starry || sunrise || wave);
#ifdef BLOOM_GRID_TEST
    direct=direct && !_forceRectangles;
    _usedGrid=direct;
#endif
    if(direct) {
        // Neighbouring pixels may address different glyphs, so hardware
        // derivatives cannot select the mip level across a cell boundary.
        float samples=64.f*layout.height/target.height;
        Grid grid={unsigned(layout.width),unsigned(layout.height),unsigned(layout.x),unsigned(layout.y),
            starry?unsigned(ninth::windowCols):0u,starry?unsigned(ninth::windowRows):0u,
            log2f(samples/1.78f),log2f(2.f*samples/1.52f),1080.f/layout.height};
        if(wave){
            float lod=log2f(64.f*1080.f/(target.height*plate.pitch*1.78f));
            grid={plate.cols,plate.rows,plate.x,plate.y,plate.w,plate.h,lod,lod+1,plate.pitch};
        }
        [enc setRenderPipelineState:wave?_waveGrid:_grid];
        [enc setFragmentBuffer:_buffers[index] offset:0 atIndex:1];
        [enc setFragmentBytes:&grid length:sizeof(grid) atIndex:2];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    } else {
        // Orbit's wash is flat outside the shadow. Clear that part in tile
        // memory and evaluate the radial function only in its support.
        if(orbit){
            double scale=target.height/1080.;
            double r=1.57*settings.spare*scale+2;
            double x=target.width*.5,y=532.*scale;
            NSUInteger left=std::max(0.,floor(x-r)),top=std::max(0.,floor(y-r));
            NSUInteger right=std::min(double(target.width),ceil(x+r));
            NSUInteger bottom=std::min(double(target.height),ceil(y+r));
            [enc setScissorRect:MTLScissorRect{left,top,right-left,bottom-top}];
        }
        [enc setRenderPipelineState:_back];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        if(orbit)[enc setScissorRect:MTLScissorRect{0,0,target.width,target.height}];
        [enc setRenderPipelineState:_type];
        [enc setVertexBuffer:_buffers[index] offset:0 atIndex:1];
        [enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:count];
    }
    [enc endEncoding];
    return [self submit:cmd drawable:drawable];
}
@end
