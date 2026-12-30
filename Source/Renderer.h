#import <MetalKit/MetalKit.h>
#include "Mode.h"
#include "AquaOptions.hpp"
#include "Aquarium/Library.hpp"
#include "InkSession.hpp"
#include "Ninth.hpp"
#include "Sunrise.hpp"

@interface Renderer : NSObject
- (instancetype)initWithDevice:(id<MTLDevice>)device shader:(NSString *)path;
- (BOOL)renderTo:(id<MTLTexture>)target drawable:(id<CAMetalDrawable>)drawable
            time:(float)time mode:(Mode)mode brightness:(float)brightness;
@property(nonatomic,assign) AquaOptions aquarium;
@property(nonatomic,assign) aquarium::Plan studioPlan;
@property(nonatomic,assign) AquaCue aquariumCue;
// A float cannot represent every tick after long uptimes. When unset,
// the renderer uses the ordinary seconds argument (e.g. still exports).
@property(nonatomic,assign) double aquariumTime;
- (void)aquariumPointer:(CGPoint)uv speed:(double)speed;
- (void)leaveAquarium;
@property(nonatomic,assign) ninth::Phase visitor;
@property(nonatomic,assign) harbour::Morning morning;
@property(nonatomic,assign) float sunriseEV;
@property(nonatomic,assign) Atmosphere atmosphere;
@property(nonatomic,assign) ink::Frame inkFrame;
@property(nonatomic,assign) BOOL hideInkButterfly;
- (void)setWideDisc:(BOOL)on;
- (void)setDensity:(NSInteger)index forMode:(Mode)mode;
- (void)setOrbitDensity:(int)columns;
@property(nonatomic,assign) NSInteger wavePercent, inkColumns, dragonPanel;
@property(nonatomic, readonly) NSUInteger draws;
#ifdef BLOOM_PAPER_TEST
- (id<MTLTexture>)testCells;
#endif
#ifdef BLOOM_NIGHT_TEST
- (id<MTLTexture>)testNightCells;
- (id<MTLTexture>)testCabinMaterial;
#endif
#ifdef BLOOM_METRICS
@property(nonatomic,readonly) double lastGPUTime;
#endif
#ifdef BLOOM_GRID_TEST
@property(nonatomic,assign) BOOL forceRectangles;
@property(nonatomic,readonly) BOOL usedGrid;
#endif
@end
