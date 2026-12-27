#pragma once
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>

// The same surface is embedded in the library and the aquarium editor.
// Input is sampled on presentation, not on every trackpad event.
@interface BloomPreviewGlass : NSView
@property(nonatomic,readonly) CAMetalLayer *surface;
@property(nonatomic,copy) void (^pointed)(CGPoint uv,double speed);
@property(nonatomic,copy) void (^departed)(void);
@property(nonatomic,copy) void (^tapped)(CGPoint uv);
@property(nonatomic,assign) BOOL interactive;
@property(nonatomic,copy) void (^resized)(void);
- (void)sizeSurface;
- (void)samplePointerAt:(double)now;
- (void)forgetPointer;
@end
