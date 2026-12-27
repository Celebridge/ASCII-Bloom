#import <Foundation/Foundation.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>

#include "Aquarium/Dragon.hpp"
#include "Aquarium/Library.hpp"
#include "Aquarium/Tank.hpp"
#include "Aquarium/Betta/Betta.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <iterator>
#include <memory>
#include <vector>

namespace {
using namespace aquarium;
constexpr int cellsWide = 256;
constexpr int imageWidth = 240;
constexpr int imageHeight = 120;
constexpr int gutter = 7;

struct Pixel {
    float r = 0, g = 0, b = 0, a = 0;
    uint8_t glyph = 0;
};

struct Raster {
    int w, h;
    std::vector<Pixel> pixels;
    Raster(int width, int height) : w(width), h(height), pixels(w * h) {}
};

struct Bounds {
    int left, top, right, bottom;
    bool empty() const { return left > right || top > bottom; }
    bool touchesEdge(const Raster &r) const {
        return left < 2 || top < 2 || right > r.w - 3 || bottom > r.h - 3;
    }
};

Bounds visibleBounds(const Raster &source) {
    Bounds b{source.w, source.h, -1, -1};
    for (int y = 0; y < source.h; ++y) {
        for (int x = 0; x < source.w; ++x) {
            if (source.pixels[y * source.w + x].a < .009f) continue;
            b.left = std::min(b.left, x);
            b.top = std::min(b.top, y);
            b.right = std::max(b.right, x);
            b.bottom = std::max(b.bottom, y);
        }
    }
    return b;
}

// The in-tank compositors blend over water. Two mattes recover their coverage
// without turning charcoal stripes, translucent shells or dark eyes into holes.
template<class Draw>
Raster isolate(Tank<cellsWide> &tank, Draw draw) {
    auto render = [&](float matte) {
        std::fill(std::begin(tank.rgb), std::end(tank.rgb), matte);
        std::fill(std::begin(tank.symbol), std::end(tank.symbol), uint8_t(0));
        std::fill(std::begin(tank.occupied), std::end(tank.occupied), uint8_t(0));
        std::fill(std::begin(tank.zz), std::end(tank.zz), -8.f);
        draw();
    };
    Raster result(cellsWide, tank.H);
    render(0);
    for (int i = 0; i < tank.N; ++i) {
        const float *color = tank.rgb + 3 * i;
        result.pixels[i] = {color[0], color[1], color[2], 0, tank.symbol[i]};
    }
    render(1);
    for (int i = 0; i < tank.N; ++i) {
        auto &p = result.pixels[i];
        const float *matte = tank.rgb + 3 * i;
        const float transmitted = (matte[0] - p.r + matte[1] - p.g + matte[2] - p.b) / 3;
        const float a = std::clamp(1 - transmitted, 0.f, 1.f);
        p = {std::clamp(p.r, 0.f, a), std::clamp(p.g, 0.f, a), std::clamp(p.b, 0.f, a), a, p.glyph};
    }
    return result;
}

Raster tankPortrait(Tank<cellsWide> &tank, int id, double scale) {
    tank.habitatID = garden;
    tank.time = 1.15;
    tank.customStock = true;
    tank.detail = species(id).action == Action::Shrimp;
    if (tank.detail) {
        // The head and antennae extend farther to the right than the abdomen
        // does to the left. Leave extra room on the nose side before cropping.
        const Tank<cellsWide>::Shrimp prawn{.395, .48, .014, -.0006, .66 * scale, id - 35};
        return isolate(tank, [&] { tank.Prawn(tank.time, prawn, 0); });
    }
    std::fill(std::begin(tank.waterDepth), std::end(tank.waterDepth), -7.f);
    tank.number = 1;
    Fish &f = tank.shoal[0];
    f = {};
    f.id = f.type = f.group = id;
    f.L = .82 * scale;
    f.beat = .32;
    f.bias = id * .17;
    f.roll = .018;
    f.spread = .84;
    f.nibble = .11;
    const double tilt = id == 30 || id == 31 ? .105 : id == 7 || id == 8 || id == 26 ? -.054 : .022;
    tank.place(f, .531, .499, .245, -.062, tilt);
    return isolate(tank, [&] { tank.schools(); });
}

// Crop the actual articulated portrait mesh. A dark matte supplies premultiplied
// pigment and coverage comes from the same depth samples as the desktop.
Raster bettaPortrait(int id){
    constexpr int w=432,h=248;
    const auto variety=fin::Kind(id-originalSpecies);
    fin::Screen fish(variety,w,h);
    std::vector<uint8_t> pixels(size_t(w)*h*4);
    auto pose=fin::portrait(1.83f,variety,.47f);
    pose.centreY=.498f;pose.pitch=.035f;
    fish.paint(pose,pixels.data());
    Raster out(w,h);
    for(int y=0;y<fish.fh;y+=fish.my)for(int x=0;x<fish.fw;x+=fish.mx){
        const int i=((y+fish.oy)/fish.my)*w+(x+fish.ox)/fish.mx;
        if(!pixels[i*4])continue;
        int total=0;
        for(int b=0;b<fish.my;b++)for(int a=0;a<fish.mx;a++)
            total+=fish.fragments[(y+b)*fish.fw+x+a].z>-3.f;
        const float alpha=total/float(fish.per);
        auto channel=[&](int c){return std::min(alpha,pixels[i*4+c]/255.f);};
        out.pixels[i]={channel(1),channel(2),channel(3),alpha,pixels[i*4]};
    }
    return out;
}

Raster dragonPortrait(Dragon<cellsWide> &fish, int id) {
    fish.select(id - 32);
    fish.m = {};
    fish.m.travel = .264;
    fish.m.beat = -.13;
    fish.m.pitch = -.028;
    fish.m.lean = .064;
    fish.pose();
    const auto middle = fish.frame(.47).at;
    for (auto &frame : fish.spine) frame.at = frame.at - middle;
    std::fill(std::begin(fish.occupied), std::end(fish.occupied), uint8_t(0));
    fish.reflections();
    fish.trunk();
    fish.fins();
    fish.face();

    Raster result(cellsWide, fish.H);
    for (int y = 0; y < fish.H; ++y) {
        for (int x = 0; x < cellsWide; ++x) {
            const int k = y * cellsWide + x;
            if (!fish.occupied[k]) continue;
            int samples = 0, material = 0, count = 0;
            double u = 0, v = 0;
            for (int row = 0; row < MY; ++row) {
                for (int col = 0; col < MX; ++col) {
                    const auto &fragment = fish.frag[(y * MY + row) * fish.wx + x * MX + col];
                    if (fragment.z < -6) continue;
                    ++samples;
                    if (fragment.material > material) {
                        material = fragment.material;
                        count = 0;
                        u = v = 0;
                    }
                    if (fragment.material == material) {
                        ++count;
                        u += fragment.u;
                        v += fragment.v;
                    }
                }
            }
            if (!count) continue;
            const auto ink = fish.paint(u / count, v / count, material, grainAt(k + 14));
            const double coverage = clip(1.32 * samples / (MX * MY));
            result.pixels[k] = {
                float(clip(ink.rgb.x / 255.) * coverage),
                float(clip(ink.rgb.y / 255.) * coverage),
                float(clip(ink.rgb.z / 255.) * coverage),
                float(coverage), uint8_t(ink.code)
            };
        }
    }
    return result;
}

// The mesh supplies solid pigment at thumbnail sizes. A faint version of the
// actual glyph ink stays visible in the retina image and vanishes on reduction.
class GlyphInk {
    static constexpr int width = 8, height = 12, glyphCount = 95;
    std::array<std::array<uint8_t, width * height>, glyphCount> atlas{};
public:
    GlyphInk() {
        auto font = CTFontCreateWithName(CFSTR("Menlo-Bold"), 11, nullptr);
        auto gray = CGColorSpaceCreateDeviceGray();
        if (font && gray) {
            for (int i = 1; i < glyphCount; ++i) {
                auto context = CGBitmapContextCreate(atlas[i].data(), width, height, 8, width, gray, kCGImageAlphaNone);
                if (!context) continue;
                const UniChar character = 32 + i;
                CGGlyph glyph{};
                if (CTFontGetGlyphsForCharacters(font, &character, &glyph, 1)) {
                    const CGFloat advance = CTFontGetAdvancesForGlyphs(font, kCTFontOrientationHorizontal, &glyph, nullptr, 1);
                    const CGPoint origin{(width - advance) * .5, 2.5};
                    CGContextSetGrayFillColor(context, 1, 1);
                    CTFontDrawGlyphs(font, &glyph, &origin, 1, context);
                }
                CGContextRelease(context);
            }
        }
        if (gray) CGColorSpaceRelease(gray);
        if (font) CFRelease(font);
    }

    double brightness(uint8_t glyph, double x, double y) const {
        if (!glyph || glyph >= glyphCount) return 1;
        const int col = int(clip(x * width, 0, width - 1));
        const int row = int(clip(y * height, 0, height - 1));
        return .942 + .116 * atlas[glyph][row * width + col] / 255.;
    }
};

std::vector<uint8_t> fit(const Raster &source, const Bounds &bounds, const GlyphInk &ink) {
    std::vector<uint8_t> rgba(imageWidth * imageHeight * 4);
    // Grid cells are taller than they are wide in the aquarium renderer.
    const double cellAspect = ar * source.h / source.w;
    const double naturalWidth = (bounds.right - bounds.left + 1) * cellAspect;
    const double naturalHeight = bounds.bottom - bounds.top + 1;
    const double scale = min((imageWidth - 2 * gutter) / naturalWidth,
                             (imageHeight - 2 * gutter) / naturalHeight);
    const double cx = (bounds.left + bounds.right + 1) * .5;
    const double cy = (bounds.top + bounds.bottom + 1) * .5;
    const double stepX = 1 / (scale * cellAspect);
    const double stepY = 1 / scale;
    constexpr int subsamples = 4;
    constexpr double weight = 1.0 / (subsamples * subsamples);
    for (int y = 0; y < imageHeight; ++y) {
        for (int x = 0; x < imageWidth; ++x) {
            std::array<double, 4> premultiplied{};
            for (int j = 0; j < subsamples; ++j) {
                const double fy = cy + (y + (j + .5) / subsamples - imageHeight * .5) * stepY;
                if (fy < 0 || fy >= source.h) continue;
                const int row = int(fy);
                for (int i = 0; i < subsamples; ++i) {
                    const double fx = cx + (x + (i + .5) / subsamples - imageWidth * .5) * stepX;
                    if (fx < 0 || fx >= source.w) continue;
                    const int col = int(fx);
                    const auto &p = source.pixels[row * source.w + col];
                    if (!p.a) continue;
                    const double light = ink.brightness(p.glyph, fx - col, fy - row);
                    premultiplied[0] += min(p.a, p.r * light);
                    premultiplied[1] += min(p.a, p.g * light);
                    premultiplied[2] += min(p.a, p.b * light);
                    premultiplied[3] += p.a;
                }
            }
            auto *out = rgba.data() + (y * imageWidth + x) * 4;
            for (int c = 0; c < 4; ++c) out[c] = uint8_t(255 * clip(premultiplied[c] * weight) + .5);
        }
    }
    return rgba;
}

bool save(std::vector<uint8_t> &rgba, NSString *path) {
    auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    if (!space) return false;
    auto context = CGBitmapContextCreate(rgba.data(), imageWidth, imageHeight, 8, imageWidth * 4,
        space, kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);
    if (!context) return false;
    auto image = CGBitmapContextCreateImage(context);
    CGContextRelease(context);
    if (!image) return false;
    auto url = [NSURL fileURLWithPath:path];
    auto dest = CGImageDestinationCreateWithURL((__bridge CFURLRef)url, CFSTR("public.png"), 1, nullptr);
    bool ok = false;
    if (dest) {
        CGImageDestinationAddImage(dest, image, nullptr);
        ok = CGImageDestinationFinalize(dest);
        CFRelease(dest);
    }
    CGImageRelease(image);
    return ok;
}
}

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc != 2) {
            std::fprintf(stderr, "Usage: BakePortraits OUTPUT_DIRECTORY\n");
            return 2;
        }
        NSString *directory = @(argv[1]);
        auto tank = std::make_unique<Tank<cellsWide>>();
        auto arowana = std::make_unique<Dragon<cellsWide>>();
        arowana->initialize();
        const GlyphInk glyphs;
        int written = 0;
        for (int id = 0; id < speciesCount; ++id) {
            if (!available(id)) continue;
            @autoreleasepool {
                double scale = 1;
                Raster source = dragon(id) ? dragonPortrait(*arowana, id) :
                                betta(id) ? bettaPortrait(id) : tankPortrait(*tank, id, scale);
                Bounds bounds = visibleBounds(source);
                while (!dragon(id) && !betta(id) && !bounds.empty() && bounds.touchesEdge(source) && scale > .42) {
                    scale *= .79;
                    source = tankPortrait(*tank, id, scale);
                    bounds = visibleBounds(source);
                }
                if (bounds.empty() || bounds.touchesEdge(source)) {
                    std::fprintf(stderr, "Portrait %d (%s) is empty or clipped\n", id, species(id).en);
                    return 3;
                }
                auto pixels = fit(source, bounds, glyphs);
                auto path = [directory stringByAppendingPathComponent:[NSString stringWithFormat:@"fish-%d.png", id]];
                if (!save(pixels, path)) {
                    std::fprintf(stderr, "Could not write portrait %d (%s)\n", id, species(id).en);
                    return 4;
                }
                ++written;
            }
        }
        std::printf("Baked %d portraits at %d×%d\n", written, imageWidth, imageHeight);
        return 0;
    }
}
