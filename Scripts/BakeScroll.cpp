// Extract nine independent luminance fields at build time. At runtime only
// the selected field is paged in, never the 30,020-pixel museum scan.
#include "Scroll.hpp"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <cstring>
#include <cstdio>
#include <vector>

int main(int argc,char **argv){
    if(argc!=3)return 1;
    auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8 *)argv[1],strlen(argv[1]),false);
    auto source=CGImageSourceCreateWithURL(url,nullptr);
    CFRelease(url);
    if(!source)return 2;
    auto image=CGImageSourceCreateImageAtIndex(source,0,nullptr);
    CFRelease(source);
    if(!image || CGImageGetWidth(image)!=30020 || CGImageGetHeight(image)!=1116)return 3;
    std::vector<unsigned char> field(scroll::bytes);
    auto gray=CGColorSpaceCreateDeviceGray();
    auto ctx=CGBitmapContextCreate(field.data(),scroll::width,scroll::height,8,scroll::width,gray,kCGImageAlphaNone);
    CGColorSpaceRelease(gray);
    if(!ctx)return 4;
    FILE *output=fopen(argv[2],"wb");
    if(!output)return 5;
    for(int x:scroll::left){
        auto piece=CGImageCreateWithImageInRect(image,CGRectMake(x-480,scroll::top,scroll::width,scroll::height));
        if(!piece || CGImageGetWidth(piece)!=scroll::width || CGImageGetHeight(piece)!=scroll::height)return 6;
        CGContextDrawImage(ctx,CGRectMake(0,0,scroll::width,scroll::height),piece);
        CGImageRelease(piece);
        if(fwrite(field.data(),1,field.size(),output)!=field.size())return 7;
    }
    CGContextRelease(ctx);
    CGImageRelease(image);
    return fclose(output)!=0;
}
