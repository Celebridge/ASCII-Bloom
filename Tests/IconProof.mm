// Display the packaged assets at native sizes. This never launches the extension.
#import <AppKit/AppKit.h>
static NSColor *gray(CGFloat value){return [NSColor colorWithSRGBRed:value green:value blue:value alpha:1];}
static void caption(NSString *text, int x, int y, NSColor *color) {
    NSDictionary *attr=@{NSFontAttributeName:[NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightMedium],NSForegroundColorAttributeName:color};
    CGFloat width=[text sizeWithAttributes:attr].width;
    [text drawAtPoint:NSMakePoint(round(x-width/2),y) withAttributes:attr];
}
int main(int argc,char **argv) {
    @autoreleasepool {
        if(argc!=4) return 2;
        NSString *set=@(argv[1]),*res=@(argv[2]);
        auto image=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:736 pixelsHigh:356 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
        [NSGraphicsContext saveGraphicsState];
        NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:image];
        NSGraphicsContext.currentContext.imageInterpolation=NSImageInterpolationNone;
        const int pos[]={98,238,342,424,552,662},sizes[]={128,64,32,16,20,40};
        NSArray *keys=@[@"icon_128x128.png",@"icon_32x32@2x.png",@"icon_32x32.png",@"icon_16x16.png",@"OrbitTemplate.png",@"OrbitTemplate@2x.png"];
        for(int i=0;i<2;++i){
            const int bottom=178*i;
            NSColor *fg=i?gray(.19):gray(.89);
            [i?gray(.95):gray(.18) setFill];NSRectFill(NSMakeRect(0,bottom,736,178));
            [i?gray(.83):gray(.30) setFill];NSRectFill(NSMakeRect(480,bottom+28,1,122));
            for(int j=0;j<6;++j){
                int n=sizes[j],h=j<4?n:n*9/10;
                NSString *file=[(j<4?set:res) stringByAppendingPathComponent:keys[j]];
                NSBitmapImageRep *icon=[[NSBitmapImageRep alloc] initWithData:[NSData dataWithContentsOfFile:file]];
                if(!icon || icon.pixelsWide!=n || icon.pixelsHigh!=h) return 3;
                NSRect box=NSMakeRect(pos[j]-n/2,bottom+102-h/2,n,h);
                if(j<4) {
                    NSImage *picture=[[NSImage alloc] initWithSize:NSMakeSize(n,n)];
                    [picture addRepresentation:icon];
                    [picture drawInRect:box fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1];
                }
                else {
                    for(int y=0;y<h;y++) for(int x=0;x<n;x++){
                        [[fg colorWithAlphaComponent:[icon colorAtX:x y:y].alphaComponent] setFill];
                        NSRectFillUsingOperation(NSMakeRect(box.origin.x+x,box.origin.y+h-1-y,1,1),NSCompositingOperationSourceOver);
                    }
                }
                caption(j<4?[NSString stringWithFormat:@"%d px",n]:(j==4?@"菜单栏 1×":@"菜单栏 2×"),pos[j],bottom+18,fg);
            }
        }
        [NSGraphicsContext restoreGraphicsState];
        return [[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@(argv[3]) atomically:YES]?0:4;
    }
}
