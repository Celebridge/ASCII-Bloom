#pragma once
#import "Renderer.h"

@interface BloomStudio : NSView
- (instancetype)initWithPlan:(aquarium::Plan)initial;
@property(nonatomic,copy) void (^applyPlan)(aquarium::Plan,NSInteger density);
@property(nonatomic,copy) void (^back)(void);
+ (void)adjustSavedDensity:(NSInteger)level previous:(NSInteger)previous plan:(aquarium::Plan)plan;
- (void)adoptDensity:(NSInteger)level forPublishedPlan:(aquarium::Plan)plan;
@property(nonatomic,copy) double (^playhead)(void);
- (void)setDesktopActive:(BOOL)active;
- (void)setPreviewDensity:(NSInteger)level speed:(double)rate light:(float)gain;
- (void)beginPreview;
- (void)endPreview;
@end
