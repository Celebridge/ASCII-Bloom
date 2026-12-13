#pragma once
#import <Cocoa/Cocoa.h>
#import "Renderer.h"

static inline NSString *BloomText(NSString *zh,NSString *en) {
    return [NSLocale.preferredLanguages.firstObject hasPrefix:@"zh"] ? zh : en;
}

@interface BloomControls : NSWindow
@property(nonatomic,copy) void (^choose)(NSInteger tag);
@property(nonatomic,copy) void (^playPause)(void);
@property(nonatomic,copy) void (^freezePrint)(void);
@property(nonatomic,copy) void (^swell)(NSInteger value);
- (void)setWavePercent:(NSInteger)value;
@property(nonatomic,copy) void (^settings)(void);
- (void)updateMode:(Mode)mode speed:(NSInteger)speed light:(NSInteger)light paused:(BOOL)paused native:(BOOL)native;
- (void)renderTime:(float)instant;
- (void)updateLogin;
@end
