// Typeset two independent source and render views on a comparison sheet.
#import <Cocoa/Cocoa.h>
static NSColor *rgb(int c){
    return [NSColor colorWithSRGBRed:(c>>16)/255.0 green:((c>>8)&255)/255.0 blue:(c&255)/255.0 alpha:1];
}
static void label(NSString *str,NSString *name,int size,int col,int x,int y){
    auto font=[NSFont fontWithName:name size:size]?:[NSFont systemFontOfSize:size];
    [str drawAtPoint:NSMakePoint(x,y) withAttributes:@{NSFontAttributeName:font,NSForegroundColorAttributeName:rgb(col)}];
}
int main(){
 @autoreleasepool{
    auto paper=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:2100 pixelsHigh:859 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:paper];
    NSGraphicsContext.currentContext.imageInterpolation=NSImageInterpolationHigh;
    [rgb(0xf8f3e8) setFill];NSRectFill(NSMakeRect(0,0,2100,859));
    NSArray *paths=@[@"Assets/Kanagawa/DP130155.jpg",@"Preview/Kanagawa/Golden.png"];
    for(int i=0;i<2;i++){
        int x=44+i*1020;
        NSImage *im=[[NSImage alloc] initWithContentsOfFile:paths[i]];
        if(!im)return 2;
        [im drawInRect:NSMakeRect(x,79,992,666) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1];
        label(i?@"ASCII Bloom  ·  原作定格":@"葛饰北斋  ·  神奈川冲浪里",@"PingFangSC-Semibold",34,0x15395a,x,774);
        label(i?@"10.00 s   /   61.8034%":@"THE MET   /   JP1847",@"Menlo",20,0x506274,x+696,783);
    }
    label(@"《富岳三十六景》  约 1830–1832 年    /    大都会艺术博物馆藏",@"PingFangSC-Regular",20,0x595853,44,27);
    label(@"固定字符网格    /    标准速度每轮 16.18034 秒",@"PingFangSC-Regular",20,0x595853,1064,27);
    [NSGraphicsContext restoreGraphicsState];
    return [[paper representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@"Preview/Kanagawa/Compare.png" atomically:YES]?0:3;
 }
}
