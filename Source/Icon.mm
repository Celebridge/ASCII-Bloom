#import <AppKit/AppKit.h>
#include "IconFrame.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

// The small masters deliberately separate the bright edge from the inner
// ring. A full-size ray-traced frame averages these two arcs together at 1x.
namespace BloomIcon {
constexpr const char micro[14][15] = {
    "..............",
    "..............",
    ".....36664....",
    "....67...563..",
    "...75.565..65.",
    "..74.6...6.36.",
    ".57.6.....75..",
    ".67.6...576...",
    ".57463675.5...",
    ".477774..6....",
    ".....4676.....",
    "..............",
    "..............",
    "..............",
};
constexpr const char small[26][27] = {
    "..........................",
    "..........................",
    "..........................",
    "..........................",
    "..........................",
    ".........24555442.........",
    ".......15766665665431.....",
    "......37753....25654443...",
    ".....4774..36663.375.344..",
    "....2764.375..573.473.44..",
    "....675.56......65.67452..",
    "...5763.7........7.575....",
    "...767.56........7575.....",
    "..3677.62........675......",
    "..5477.62......46773......",
    ".57177.45...3576574.......",
    ".75367767777764..7........",
    ".55677777754....73........",
    "..32232..67633674.........",
    "...........4664...........",
    "..........................",
    "..........................",
    "..........................",
    "..........................",
    "..........................",
    "..........................",
};
// Top-left origin for the pixel masters used by the Dock and Launchpad.
constexpr int colors[]={0x151514,0x30302f,0x4b4a48,0x71706d,0x9c9a94,0xc3c0b7,0xe1dfd6,0xfffdf5};
static NSColor *rgb(int c) {
    return [NSColor colorWithSRGBRed:(c>>16)/255. green:((c>>8)&255)/255. blue:(c&255)/255. alpha:1];
}
static void plate(int size) {
    // A quiet warm graphite plate, transparent outside the macOS icon bounds.
    const CGFloat inset=size<=16 ? 1 : round(size*100./1024);
    const CGFloat side=size-2*inset;
    CGFloat radius=.225*side;
    NSRect rect=NSMakeRect(inset,inset,side,side);
    NSBezierPath *base=[NSBezierPath bezierPathWithRoundedRect:rect xRadius:radius yRadius:radius];
    [rgb(colors[0]) setFill]; [base fill];
    if(size<32) return;
    [NSGraphicsContext saveGraphicsState];
    [base addClip];
    NSGradient *edge=[[NSGradient alloc] initWithColors:@[rgb(0x111110),rgb(0x151514),rgb(0x151514),rgb(0x232320)]
                                          atLocations:(const CGFloat[]){0,.27,.70,1} colorSpace:NSColorSpace.sRGBColorSpace];
    [edge drawInRect:rect angle:90];
    if(size>=64){
        CGFloat stroke=std::max(.75,size/400.);
        [NSGraphicsContext saveGraphicsState];
        [base setLineWidth:2*stroke]; [[rgb(0xbcb8ab) colorWithAlphaComponent:.15] setStroke]; [base stroke];
        [NSGraphicsContext restoreGraphicsState];
    }
    [NSGraphicsContext restoreGraphicsState];
}
template<size_t N>
static void pixels(const char (&rows)[N][N+1],int size,int step) {
    const int edge=(size-int(N)*step)/2;
    CGContextRef ctx=NSGraphicsContext.currentContext.CGContext;
    CGContextSetShouldAntialias(ctx,false);
    for(int level=1;level<=7;++level){
        NSColor *ink=rgb(colors[level]);
        [ink setFill];
        for(int j=0;j<int(N);++j) {
            if(strlen(rows[j])!=N) { fprintf(stderr,"Invalid pixel row %d\n",j); exit(2); }
            for(int i=0;i<int(N);++i)if(rows[j][i]=='0'+level) {
                // The bright, approaching side weighs slightly more. Centre the
                // visible footprint rather than the ray-tracer's square sensor.
                CGRect square=CGRectMake(edge+(i+(N>14?1:0))*step,size-edge-(j+1)*step,step,step);
                CGContextFillRect(ctx,square);
            }
        }
    }
}
// A separate 20 x 18 pt monochrome master. The small app icon includes
// space for a rounded plate. That inset made its mark too small in the bar.
static BOOL writeTemplate(NSString *path,int scale) {
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr
        pixelsWide:20*scale pixelsHigh:18*scale bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES
        isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    if(!rep)return NO;
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    auto ctx=NSGraphicsContext.currentContext.CGContext;
    CGContextScaleCTM(ctx,scale,scale);
    CGContextClearRect(ctx,CGRectMake(0,0,20,18));
    CGContextTranslateCTM(ctx,10,8.6);
    CGContextRotateCTM(ctx,19*M_PI/180.);
    CGContextSetGrayStrokeColor(ctx,0,1);
    CGContextSetLineCap(ctx,kCGLineCapRound);
    CGContextSetLineJoin(ctx,kCGLineJoinRound);
    // The bowed far side, the rim of the shadow and the near-side disc.
    CGContextSetLineWidth(ctx,1.65);
    CGContextMoveToPoint(ctx,-7.45,-1.05);
    CGContextAddCurveToPoint(ctx,-7,3.15,-3.86,6.18,-.04,6.18);
    CGContextAddCurveToPoint(ctx,3.92,6.18,6.76,3.36,7.22,.04);
    CGContextStrokePath(ctx);
    CGContextSetLineWidth(ctx,scale==1?1.24:1.14);
    CGContextStrokeEllipseInRect(ctx,CGRectMake(-4.23,-5.83,8.46,9.64));
    CGContextSetLineWidth(ctx,1.26);
    CGContextMoveToPoint(ctx,6.68,1.94);
    CGContextAddCurveToPoint(ctx,12.44,.36,8.45,-1.65,3.46,-2.17);
    CGContextStrokePath(ctx);
    CGContextSetLineWidth(ctx,1.95);
    CGContextMoveToPoint(ctx,-6.52,1.55);
    CGContextAddCurveToPoint(ctx,-14.13,-2.24,-3.7,-3.47,4.1,-2.1);
    CGContextStrokePath(ctx);
    [NSGraphicsContext restoreGraphicsState];
    return [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path atomically:YES];
}
static BOOL writeIcon(NSString *path,int size){
    NSBitmapImageRep *image=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr
        pixelsWide:size pixelsHigh:size bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES
        isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:image];
    CGContextClearRect(NSGraphicsContext.currentContext.CGContext,CGRectMake(0,0,size,size));
    plate(size);
    switch(size) {
        case 16: pixels(micro,16,1); break;
        case 32: pixels(small,32,1); break;
        case 64: pixels(frame48,64,1); break;
        case 128: pixels(frame48,128,2); break;
        case 256: pixels(frame64,256,3); break;
        case 512: pixels(frame80,512,5); break;
        case 1024: pixels(frame80,1024,10); break;
        default: return NO;
    }
    [NSGraphicsContext restoreGraphicsState];
    NSData *png=[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    return [png writeToFile:path atomically:YES];
}
}
int main() {
    @autoreleasepool {
        for(int base : {16,32,128,256,512}) for(int scale : {1,2}) {
            NSString *name=[NSString stringWithFormat:@"build/Bloom.iconset/icon_%dx%d%@.png",base,base,scale==2?@"@2x":@""];
            if(!BloomIcon::writeIcon(name,base*scale)) return 1;
        }
        if(!BloomIcon::writeTemplate(@"build/OrbitTemplate.png",1) ||
           !BloomIcon::writeTemplate(@"build/OrbitTemplate@2x.png",2)) return 1;
    }
}
