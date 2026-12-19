#pragma once
#import <Cocoa/Cocoa.h>
#import "Renderer.h"

static inline NSString *BloomText(NSString *zh,NSString *en) {
    return [NSLocale.preferredLanguages.firstObject hasPrefix:@"zh"] ? zh : en;
}

static inline NSArray<NSString *> *densityLabels(Mode mode) {
    if(mode==Mode::Inkwell)return @[@"576",@"720",@"864",@"1008"];
    if(mode==Mode::BlackHole)return @[@"432",@"575",@"720",@"864"];
    return @[BloomText(@"疏",@"Low"),BloomText(@"标准",@"Standard"),BloomText(@"密",@"High"),BloomText(@"极密",@"Ultra")];
}

@interface BloomControls : NSWindow
@property(nonatomic,copy) void (^choose)(NSInteger tag);
@property(nonatomic,copy) void (^playPause)(void);
@property(nonatomic,copy) void (^freezePrint)(void);
@property(nonatomic,copy) void (^toggleInkButterfly)(void);
@property(nonatomic,copy) void (^swell)(NSInteger value);
- (void)setInkFrame:(ink::Frame)frame;
- (void)setHideInkButterfly:(BOOL)hidden;
- (void)setDensity:(NSInteger)value forMode:(Mode)mode;
- (void)setWavePercent:(NSInteger)value;
@property(nonatomic,copy) void (^settings)(void);
- (void)updateMode:(Mode)mode speed:(NSInteger)speed light:(NSInteger)light paused:(BOOL)paused native:(BOOL)native;
- (void)renderTime:(float)instant;
- (void)updateLogin;
@end
