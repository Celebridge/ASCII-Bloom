#pragma once
#import <Cocoa/Cocoa.h>
#import "Renderer.h"

static inline NSString *BloomText(NSString *zh,NSString *en) {
    return [NSLocale.preferredLanguages.firstObject hasPrefix:@"zh"] ? zh : en;
}

static inline NSArray<NSString *> *densityLabels(Mode mode) {
    if(mode==Mode::Inkwell || isPaper(mode))return @[@"576",@"720",@"864",@"1008"];
    if(mode==Mode::BlackHole)return @[@"432",@"575",@"720",@"864"];
    return @[BloomText(@"疏",@"Low"),BloomText(@"标准",@"Standard"),BloomText(@"密",@"High"),BloomText(@"极密",@"Ultra")];
}

// Chapter names belong to this adaptation, in handscroll reading order.
static inline NSArray<NSString *> *chapterTitles(){
    return @[BloomText(@"一  ·  出岫",@"1  ·  Emerging"), BloomText(@"二  ·  听风",@"2  ·  Listening"),
             BloomText(@"三  ·  俯岩",@"3  ·  On the Crag"), BloomText(@"四  ·  抱珠",@"4  ·  The Pearl"),
             BloomText(@"五  ·  回澜",@"5  ·  The Eddy"), BloomText(@"六  ·  白霓",@"6  ·  White Rainbow"),
             BloomText(@"七  ·  逐浪",@"7  ·  Surfacing"), BloomText(@"八  ·  行雨",@"8  ·  Rainfall"),
             BloomText(@"九  ·  归云",@"9  ·  Into Cloud")];
}

@interface BloomControls : NSWindow
@property(nonatomic,copy) void (^choose)(NSInteger tag);
@property(nonatomic,copy) void (^playPause)(void);
@property(nonatomic,copy) void (^freezePrint)(void);
@property(nonatomic,copy) void (^toggleInkButterfly)(void);
@property(nonatomic,copy) void (^swell)(NSInteger value);
- (void)setDragonPanel:(NSInteger)value;
- (void)setInkFrame:(ink::Frame)frame;
- (void)setHideInkButterfly:(BOOL)hidden;
- (void)setDensity:(NSInteger)value forMode:(Mode)mode;
- (void)setWavePercent:(NSInteger)value;
@property(nonatomic,copy) void (^settings)(void);
- (void)updateMode:(Mode)mode speed:(NSInteger)speed light:(NSInteger)light paused:(BOOL)paused native:(BOOL)native;
- (void)renderTime:(float)instant;
- (void)updateLogin;
@end
