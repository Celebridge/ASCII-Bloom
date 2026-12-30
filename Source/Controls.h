#pragma once
#import <Cocoa/Cocoa.h>
#import "Renderer.h"
#include "Catalog.hpp"

static inline NSString *BloomText(NSString *zh,NSString *en) {
    return [NSLocale.preferredLanguages.firstObject hasPrefix:@"zh"] ? zh : en;
}

static inline NSString *titleForScene(Mode mode) {
    const auto &spec=sceneSpec(mode);
    NSArray *en=@[@"Orbit",@"The Great Wave",@"The Starry Night",@"Impression, Sunrise",
        @"Mid-Autumn",@"Nine Dragons",@"Paper Crane",@"Amber",@"Shallow Stream",
        @"Green Valley",@"Arowana",@"Haoliang",@"My Aquarium",
        @"Listening to Rain",@"Night Train",@"Blue Passage",@"Silent Snow"];
    return BloomText(mode==Mode::Haoliang?@"濠梁":@(spec.title),en[int(mode)-2]);
}

static inline NSArray<NSString *> *densityLabels(Mode mode) {
    if(isAquarium(mode))return @[@"432",@"576",@"720",@"864",@"1008",@"1152"];
    if(mode==Mode::Inkwell || isPaper(mode) || isNocturne(mode))return @[@"576",@"720",@"864",@"1008"];
    if(mode==Mode::BlackHole)return @[@"432",@"575",@"720",@"864"];
    return @[BloomText(@"疏",@"Low"),BloomText(@"标准",@"Standard"),BloomText(@"密",@"High"),BloomText(@"极密",@"Ultra")];
}

static inline NSArray<NSString *> *aquariumTitles() {
    return @[BloomText(@"旧缸",@"Amber"),BloomText(@"浅溪",@"Shallow Stream"),
             BloomText(@"青谷",@"Green Valley"),BloomText(@"裸缸·龙鱼",@"Arowana"),
             BloomText(@"濠梁",@"Haoliang"),BloomText(@"我的鱼缸",@"My Aquarium")];
}

static inline NSString *editAquariumTitle() { return BloomText(@"布置鱼缸…",@"Edit Aquarium…"); }

static inline NSArray<NSString *> *strainTitles() {
    return @[BloomText(@"超级红龙",@"Super Red"),BloomText(@"过背金龙",@"Crossback Gold"),BloomText(@"银龙",@"Silver")];
}

static inline NSString *closeUpTitle(BOOL close) {
    return close?BloomText(@"回到全缸",@"Return to tank"):BloomText(@"看小虾",@"Shrimp close-up");
}

static inline NSString *displayTitle(Mode mode) {
    return mode==Mode::Creek?BloomText(@"水流加急",@"Quicken current"):BloomText(@"燕子展鳍",@"Show fins");
}

enum class Choice : NSInteger { Scene=1, Speed, Light, Density, Chapter, Strain, Aquarium, Moment };
constexpr NSInteger choiceStride=100;
constexpr NSInteger choiceTag(Choice kind,NSInteger index) { return NSInteger(kind)*choiceStride+index; }
enum class AquariumAction : NSInteger { CloseUp, Show, Tap, Pointer, Edit };
constexpr NSInteger aquariumTag(AquariumAction action) { return choiceTag(Choice::Aquarium,NSInteger(action)); }

// Chapter names belong to this adaptation, in handscroll reading order.
static inline NSArray<NSString *> *chapterTitles(){
    return @[BloomText(@"一  ·  出岫",@"1  ·  Emerging"), BloomText(@"二  ·  听风",@"2  ·  Listening"),
             BloomText(@"三  ·  俯岩",@"3  ·  On the Crag"), BloomText(@"四  ·  抱珠",@"4  ·  The Pearl"),
             BloomText(@"五  ·  回澜",@"5  ·  The Eddy"), BloomText(@"六  ·  白霓",@"6  ·  White Rainbow"),
             BloomText(@"七  ·  逐浪",@"7  ·  Surfacing"), BloomText(@"八  ·  行雨",@"8  ·  Rainfall"),
             BloomText(@"九  ·  归云",@"9  ·  Into Cloud")];
}

@interface BloomControls : NSWindow
@property(nonatomic,copy) void (^goBack)(void);
@property(nonatomic,copy) double (^playhead)(void);
@property(nonatomic,copy) void (^redrawStill)(void);
@property(nonatomic,readonly) BOOL isEditingTank;
- (void)showEditor:(NSView *)page;
- (void)showLibrary;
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
- (void)setAquarium:(AquaOptions)options cue:(AquaCue)cue mode:(Mode)mode paused:(BOOL)paused;
- (void)setStudioPlan:(aquarium::Plan)plan;
@property(nonatomic,copy) void (^settings)(void);
- (void)updateMode:(Mode)mode speed:(NSInteger)speed light:(NSInteger)light paused:(BOOL)paused native:(BOOL)native;
- (void)renderTime:(float)instant aquariumTime:(double)mediaTime;
- (void)updateLogin;
@end
