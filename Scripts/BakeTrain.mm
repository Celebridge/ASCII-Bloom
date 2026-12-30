#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <ImageIO/ImageIO.h>
#include <simd/simd.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using RGBA=simd_float4;
using RGB=simd_float3;
static float clip(float x){return std::clamp(x,0.f,1.f);}
static float ease(float a,float b,float x){
    float t=clip((x-a)/(b-a));
    return t*t*(3.f-2.f*t);
}
struct Source {
    int w,h;
    std::vector<uint8_t> pixels;
    Source(NSString *file,int width,int height):w(width),h(height),pixels(w*h*4){
        auto url=[NSURL fileURLWithPath:[@"Assets/Train" stringByAppendingPathComponent:file]];
        auto src=CGImageSourceCreateWithURL((__bridge CFURLRef)url,nullptr);
        auto image=src?CGImageSourceCreateImageAtIndex(src,0,nullptr):nullptr;
        if(!image || CGImageGetWidth(image)!=size_t(w) || CGImageGetHeight(image)!=size_t(h)){
            NSLog(@"Wrong train source or dimensions: %@",file);exit(1);
        }
        auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(pixels.data(),w,h,8,w*4,cs,
            kCGBitmapByteOrder32Big|kCGImageAlphaPremultipliedLast);
        if(!ctx)exit(1);
        CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);
        CGContextRelease(ctx);CGColorSpaceRelease(cs);
        CGImageRelease(image);CFRelease(src);
    }
    RGBA pixel(int i,int j)const{
        auto p=&pixels[4*(std::clamp(i,0,w-1)+std::clamp(j,0,h-1)*w)];
        return RGBA{float(p[0]),float(p[1]),float(p[2]),float(p[3])}/255.f;
    }
    RGBA at(float x,float y)const{
        int i=int(floorf(x)),j=int(floorf(y));
        float u=x-i,v=y-j;
        return (pixel(i,j)*(1-u)+pixel(i+1,j)*u)*(1-v)+(pixel(i,j+1)*(1-u)+pixel(i+1,j+1)*u)*v;
    }
};

#include "TrainAtlas.hpp"
#include <array>

// Source coordinates below are pixel centres in the chosen 1672 x 941
// painting. The original is never modified. We register each surface in
// isolation so moving a near bank cannot uncover a second copy underneath.
struct GuidePoint {float x,y;};
template<int N> static float curve(const GuidePoint (&points)[N],float x){
    if(x<=points[0].x)return points[0].y;
    for(int i=1;i<N;i++)if(x<=points[i].x){
        auto a=points[i-1],b=points[i];
        return a.y+(x-a.x)*(b.y-a.y)/(b.x-a.x);
    }
    return points[N-1].y;
}
static float fold(float x,float n){
    return n-fabsf(x-floorf(x/(2*n))*2*n-n);
}
static RGBA layer(RGB rgb,float alpha=1){
    return RGBA{rgb.r,rgb.g,rgb.b,1.f}*alpha;
}

struct RiverBend {
    Source source{@"RiverBend.png",1672,941};
    static float treeTop(float x){
        static constexpr GuidePoint tree[]={{0,350},{42,373},{71,387},{104,385},{155,369},
            {190,319},{205,323},{222,341},{251,352},{283,389},{319,363},{355,344},
            {405,371},{430,383},{465,380},{493,373},{520,398},{575,395},{602,410},
            {651,440},{682,429},{706,449},{758,460},{781,472},{791,498},{805,505},{826,522}};
        return curve(tree,x);
    }
    static float shoreline(float x){
        static constexpr GuidePoint river[]={{-330,542},{-240,551},{-147,574},{-58,590},{0,592},{45,587},{183,569},
            {300,561},{419,553},{500,544},{595,536},{684,533},{731,529},{806,525},{832,524}};
        return curve(river,x);
    }
    RGBA carriage(float x,float y)const{
        // The metal sill, wooden wall, lamp, curtain, and headrest are all
        // in the same perspective drawing. The near edge is out of shot.
        static constexpr GuidePoint sill[]={{0,1108},{432,940},{610,873},{832,784},
            {1016,713},{1155,660},{1265,618},{1320,598},{1672,460}};
        static constexpr GuidePoint jamb[]={{0,1331},{116,1330},{298,1328},{469,1326},
            {535,1325},{565,1323},{597,1319},{620,1318},{650,1321}};
        static constexpr GuidePoint overhead[]={{0,-750},{1167,-1},{1231,35},{1303,77},{1332,92}};
        float inside=std::min({curve(sill,x)-y,curve(jamb,y)-x,y-curve(overhead,x)});
        // The small runner at the end of the overhead rail is in the glass.
        float hook=std::max(fabsf(x-1310.f)-7.f,fabsf(y-76.f)-11.f);
        float opacity=1.f-ease(-1.f,1.35f,std::min(inside,hook));
        return layer(source.at(x,y).rgb,opacity);
    }
    RGBA mountains(float x,float y)const{
        // Open sky and the distant mountain chain. Use adjoining painted
        // hillside pigment under the moving treeline, never a town light.
        float last=std::min(1266.f,1156.f+1.68f*y);
        x=last-fabsf(last-x);
        // A continuous ridge behind the foreground tree line. The
        // envelope stays above painted roofs even where trees obscure it.
        float height=std::min(423.f,308.f+.158f*x+5.f*sinf(x*.021f));
        RGB c=source.at(x,std::min(y,height)).rgb;
        if(y>height-9.f){
            float shade=ease(353.f,495.f,y);
            float slope=8.f*sinf(.021f*x)+4.f*cosf(.0683f*x);
            float hillY=std::clamp(.59f*y+116.f+slope,257.f,425.f);
            auto surface=source.at(735.f+x*.37f,hillY).rgb;
            auto local=source.at(x,303.f+fold(y+13.f*sinf(.009f*x),25.f)).rgb;
            float ridge=ease(368.f,432.f,y+22.f*sinf(x*.0071f)+slope);
            RGB hidden=(.77f*surface+.23f*local)*(.93f-.19f*ridge);
            hidden+=(RGB{.092f,.169f,.254f}-hidden)*(.67f*shade);
            float t=ease(height-9.f,height+27.f,y);
            c=c*(1.f-t)+hidden*t;
        }
        return layer(c);
    }
    RGBA village(float x,float y)const{
        float foot=shoreline(x);
        if(x>828 || y>foot+1.5f)return {};
        if(x<0){
            float t=ease(-307.f,-6.f,x);
            float height=t*(234.f+17.f*sinf(.033f*x)+9.f*cosf(.129f*x));
            float top=foot-height+8.f*sinf(x*.25f)+4.f*cosf(x*.42f);
            if(y<top-4.f)return {};
            float h=foot-y;
            float row=363.f+fold(h*.63f+.26f*x,29.f);
            RGB far=source.at(10.f+fold(x*.63f,185.f),row).rgb;
            RGB grove=source.at(16.f+fold(x+.19f*h,92.f),479.f+fold(h*.76f,44.f)).rgb;
            float wall=ease(0.f,5.f,h)*ease(34.f,24.f,h);
            auto stone=source.at(32.f+fold(x*.67f,186.f),546.f+fold(h*.8f,22.f)).rgb;
            RGB wood=far*ease(27.f,191.f,h)+grove*ease(191.f,27.f,h);
            RGB color=wood+(stone-wood)*(wall*.85f);
            return layer(color,ease(top-2.f,top+3.f,y)*ease(-307.f,-282.f,x)*ease(foot+1.f,foot-1.f,y));
        }
        if(y<treeTop(x)-7.f)return {};
        auto c=source.at(x,y);
        float contour=(c.g-c.b)*30.f+4.5f*sinf(x*.32f)*sinf(y*.53f);
        float a=ease(-2.f,3.f,y-treeTop(x)+contour)*ease(828.f,808.f,x);
        return layer(c.rgb,a*ease(-1.1f,1.f,foot-y));
    }
    RGBA signal(float x)const{
        // A light's horizontal position is indexed by the same physical
        // point as its corresponding house. The water shader determines
        // the extent, distortion and colour of the broken reflections.
        float foot=shoreline(x), amount=0;
        if(x>0 && x<805){
            for(int j=2;j<121;j+=2){
                auto c=source.at(x,foot-j);
                amount+=clip((c.r-c.b-.022f)*2.6f)*ease(.32f,.79f,c.r);
            }
        }
        return {clip(amount*.104f),clip((foot-490.f)/168.f),0.f,1.f};
    }
    RGB mixTrees(float y)const{
        return source.at(950.f,y).rgb;
    }
    RGBA farBank(float x,float y)const{
        // A low, distant strip across the lake. Preserve the tower as a
        // single landmark. Joining sections fall in unlit tree canopies.
        float u=fold(x+9.f,456.f);
        float sx=804.f+u;
        if(x>451 && sx>868 && sx<940)sx=988.f+(sx-868.f)*.81f;
        float top=sx>875&&sx<925?442.f:452.f+12.f*sinf(.045f*sx)+8.f*sinf(.008f*sx);
        float bottom=506.f+1.1f*sinf(.006f*sx);
        RGB c=source.at(sx,y).rgb;
        float alpha=ease(top-15.f,top+12.f,y)*ease(bottom+2.f,bottom-.5f,y);
        if(x>450.f){
            float strength=.36f+.64f*ease(.09f,.8f,.54f+.35f*cosf(x*.042f)+.24f*sinf(x*.104f));
            if(c.r>c.b)c*=strength;
        }
        // A shore light may only be mirrored if present at this column.
        // Join the two unlit ends of the panorama under the same trees.
        if(x<34.f || x>1246.f) {
            float w=ease(.0f,34.f,std::min(x,1280.f-x));
            c=mixTrees(y)*(1.f-w)+c*w;
        }
        return layer(c,alpha);
    }
    RGBA grass(float x,float v)const{
        // Plants form a separate vertical fringe. Exclude the blue lake,
        // the two silver rail heads, and reflections above the grass.
        float bottom=932.f-.290f*x;
        float span=271.f-.163f*x;
        float y=bottom-(1.f-v)*span;
        auto c=source.at(x,y);
        float blade=ease(-.116f,-.025f,c.g-c.b);
        float base=ease(.32f,.60f,v);
        float coverage=std::max(base,blade*ease(.066f,.28f,v));
        coverage*=1.f-ease(.16f,.43f,c.r-c.b)*ease(.55f,.1f,v);
        c.rgb=simd_min(c.rgb,RGB{.59f,.62f,.525f});
        coverage*=ease(.0f,.074f,v);
        return layer(c.rgb,coverage);
    }
    RGBA material(float x,float y)const{
        if(y<720)return carriage(x*(1672.f/1280.f),y*(941.f/720.f));
        if(y<1128)return mountains(x*1.02f,(y-720.f)*536.f/408.f);
        if(y<1448)return village(x-336.f,y-1128.f+285.f);
        if(y<1452)return signal(x-336.f);
        if(y<1548)return farBank(x,y-1452.f+417.f);
        return grass(x,(y-1548.f)/116.f);
    }
};
int main(int argc,char **argv){@autoreleasepool{
    if(argc!=2)return 2;
    RiverBend picture;
    std::vector<uint8_t> bytes(trainAtlas::size);
    constexpr int samples=2;
    for(int y=0;y<trainAtlas::height;y++)for(int x=0;x<trainAtlas::width;x++){
        RGBA sum={};
        for(int j=0;j<samples;j++)for(int i=0;i<samples;i++)
            sum+=picture.material(x+(i+.5f)/samples,y+(j+.5f)/samples);
        for(int c=0;c<4;c++)bytes[(y*trainAtlas::width+x)*4+c]=uint8_t(clip(sum[c]/(samples*samples))*255.f+.5f);
    }
    NSData *data=[NSData dataWithBytes:bytes.data() length:bytes.size()];
    return [data writeToFile:@(argv[1]) atomically:YES]?0:1;
}}
