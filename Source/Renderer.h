#import <MetalKit/MetalKit.h>
#include "Mode.h"
#include "Ninth.hpp"
#include "Sunrise.hpp"

@interface Renderer : NSObject
- (instancetype)initWithDevice:(id<MTLDevice>)device shader:(NSString *)path;
- (BOOL)renderTo:(id<MTLTexture>)target drawable:(id<CAMetalDrawable>)drawable
            time:(float)time mode:(Mode)mode brightness:(float)brightness;
@property(nonatomic,assign) ninth::Phase visitor;
@property(nonatomic,assign) harbour::Morning morning;
@property(nonatomic,assign) float sunriseEV;
@property(nonatomic,assign) Atmosphere atmosphere;
- (void)setWideDisc:(BOOL)on;
- (void)setOrbitDensity:(int)columns;
@property(nonatomic,assign) NSInteger wavePercent;
@property(nonatomic, readonly) NSUInteger draws;
#ifdef BLOOM_GRID_TEST
@property(nonatomic,assign) BOOL forceRectangles;
@property(nonatomic,readonly) BOOL usedGrid;
#endif
@end
