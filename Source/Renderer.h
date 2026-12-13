#import <MetalKit/MetalKit.h>
#include "Mode.h"
#include "Ninth.hpp"

@interface Renderer : NSObject
- (instancetype)initWithDevice:(id<MTLDevice>)device shader:(NSString *)path;
- (BOOL)renderTo:(id<MTLTexture>)target drawable:(id<CAMetalDrawable>)drawable
            time:(float)time mode:(Mode)mode brightness:(float)brightness;
@property(nonatomic,assign) ninth::Phase visitor;
@property(nonatomic,assign) Atmosphere atmosphere;
@property(nonatomic,assign) NSInteger wavePercent;
@property(nonatomic, readonly) NSUInteger draws;
@end
