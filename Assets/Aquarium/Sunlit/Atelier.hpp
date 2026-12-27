#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace atelier {
namespace detail {

constexpr float pi = 3.141592653589793f;
constexpr float infinity = std::numeric_limits<float>::infinity();

struct Vec {
    float x, y, z;
    constexpr Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
    constexpr Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
    constexpr Vec operator*(float s) const { return {x * s, y * s, z * s}; }
    constexpr Vec operator/(float s) const { return {x / s, y / s, z / s}; }
    constexpr Vec operator*(Vec b) const { return {x * b.x, y * b.y, z * b.z}; }
};

constexpr float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(Vec a) { return std::sqrt(dot(a, a)); }
inline Vec unit(Vec a) { return a / std::max(.00001f, length(a)); }
inline Vec absorb(Vec a) { return {std::abs(a.x), std::abs(a.y), std::abs(a.z)}; }
inline float clamp(float x) { return std::clamp(x, 0.f, 1.f); }
inline float blend(float a, float b, float t) { return a + (b - a) * t; }
inline Vec blend(Vec a, Vec b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float t) {
    float s = clamp((t - a) / (b - a));
    return s * s * (3.f - 2.f * s);
}
inline float square(float x) { return x * x; }
inline float bell(float x) { return std::exp(-square(x)); }
inline float frac(float x) { return x - std::floor(x); }
inline float wave(float x) { return .5f + .5f * std::sin(x); }

inline std::uint32_t hash(std::uint32_t h) {
    h ^= h >> 16;
    h *= 0x7feb352dU;
    h ^= h >> 15;
    h *= 0x846ca68bU;
    return h ^ (h >> 16);
}
inline float random(std::uint32_t i) { return float(hash(i) >> 8) * (1.f / 16777216.f); }
inline std::uint32_t coords(int x, int y, std::uint32_t seed) {
    return std::uint32_t(x) * 0x1f123bb5U + std::uint32_t(y) * 0x5f356495U + seed * 65537U;
}
inline float noise(float x, float y, std::uint32_t seed = 1) {
    const int i = int(std::floor(x)), j = int(std::floor(y));
    const float u = smooth(0, 1, x - i), v = smooth(0, 1, y - j);
    return blend(blend(random(coords(i, j, seed)), random(coords(i + 1, j, seed)), u),
                 blend(random(coords(i, j + 1, seed)), random(coords(i + 1, j + 1, seed)), u), v);
}
inline float grain(float x, float y, std::uint32_t seed = 1) {
    return .65f * noise(x, y, seed) + .35f * noise(x * 2.17f, y * 2.17f, seed + 1);
}

struct Ray { Vec o, d; };
struct Camera {
    Vec eye{0, 3.8f, 11.4f};
    Vec forward{0, -.0757f, -.9971f};
    Vec up{0, .9971f, -.0757f};
    constexpr static float height = .377f;
    Ray ray(float x, float y) const {
        return {eye, unit(forward + up * ((1 - 2*y) * height) +
            Vec{(2*x - 1) * height * 16.f/9, 0, 0})};
    }

};

struct Frame {
    Vec center;
    float c, s, rollC, rollS;
    Frame(Vec position, float turn, float roll = 0)
        : center(position), c(std::cos(turn)), s(std::sin(turn)),
          rollC(std::cos(roll)), rollS(std::sin(roll)) {}
    Vec direction(Vec p) const {
        float x = p.x*c - p.z*s;
        return {x*rollC + p.y*rollS, p.y*rollC - x*rollS, p.z*c + p.x*s};
    }
    Vec local(Vec p) const { return direction(p - center); }
    Vec worldDirection(Vec p) const {
        const float x = p.x*rollC - p.y*rollS;
        return {x*c + p.z*s, p.x*rollS + p.y*rollC, p.z*c - x*s};
    }
    Ray local(Ray r) const { return {local(r.o), direction(r.d)}; }
};

enum class Material { porcelain, basalt, lacquer, slate, leaf, stem, metal };

struct Hit {
    float t = infinity;
    Vec p{}, local{}, normal{};
    Material material = Material::basalt;
    int index = 0;
};

struct Ring { Frame frame; float radius, breadth, thickness; };
struct Rock { Frame frame; Vec radii; int index; };
struct Panel { Frame frame; Vec size; int index; Material material; };
struct Leaf { Frame frame; Vec radii; int index; };
struct Stem { Vec start, end; float radius; Material material = Material::stem; };
struct Glass { Frame frame; float width, spring, rise, slope, strength; };

struct Scene {
    int theme;
    Camera camera;
    std::vector<Ring> rings;
    std::vector<Rock> rocks;
    std::vector<Panel> panels;
    std::vector<Leaf> leaves;
    std::vector<Stem> stems;
    std::vector<Glass> glass;
};

inline float sphereNear(Ray ray, float radius) {
    const float m = dot(ray.o, ray.d);
    const float disc = square(m) - dot(ray.o, ray.o) + square(radius);
    if (disc <= 0) return infinity;
    return -m - std::sqrt(disc);
}

inline float ringSdf(Vec p, const Ring& ring) {
    float r = std::hypot(p.x, p.y);
    const float theta = std::atan2(p.y, p.x);
    r -= ring.radius + .012f * std::sin(5*theta) + .008f * std::cos(9*theta);
    constexpr float rounding = .143f;
    const float a = std::abs(r) - ring.breadth + rounding;
    const float b = std::abs(p.z) - ring.thickness + rounding;
    return std::hypot(std::max(a, 0.f), std::max(b, 0.f)) + std::min(std::max(a, b), 0.f) - rounding;
}

inline void intersect(const Ring& ring, Ray ray, Hit& hit) {
    const Ray r = ring.frame.local(ray);
    float t = sphereNear(r, ring.radius + ring.breadth + .16f);
    if (t >= hit.t) return;
    const float end = std::min(hit.t, t + 2.f*(ring.radius + ring.breadth + .16f));
    for (int i = 0; i < 52 && t < end; ++i) {
        const Vec p = r.o + r.d*t;
        const float d = ringSdf(p, ring);
        if (d < .003f) {
            constexpr float e = .005f;
            const Vec n = unit({ringSdf(p + Vec{e,0,0}, ring) - ringSdf(p - Vec{e,0,0}, ring),
                                ringSdf(p + Vec{0,e,0}, ring) - ringSdf(p - Vec{0,e,0}, ring),
                                ringSdf(p + Vec{0,0,e}, ring) - ringSdf(p - Vec{0,0,e}, ring)});
            hit = {t, ray.o + ray.d*t, p, ring.frame.worldDirection(n), Material::porcelain, 0};
            return;
        }
        t += d * .86f;
    }
}

inline float rockSdf(Vec p, Vec axes, int index) {
    p = p * Vec{1/axes.x, 1/axes.y, 1/axes.z};
    const float seed = float(index % 11);
    const float profile = 1.f + .11f*std::sin(2.4f*p.x + 1.7f*p.z + seed) *
        std::cos(3*p.y - 1.1f*p.z) + .041f*std::sin(6.6f*p.x - 3.1f*p.y + 1.4f*p.z + seed);
    return (length(p) - profile)*std::min({axes.x, axes.y, axes.z});
}

inline void intersect(const Rock& rock, Ray ray, Hit& hit) {
    const Ray r = rock.frame.local(ray);
    const Vec inverse{1/rock.radii.x, 1/rock.radii.y, 1/rock.radii.z};
    const Vec d = r.d * inverse;
    const float speed = length(d);
    const Ray stretch{r.o * inverse, d / speed};
    float t = sphereNear(stretch, 1.17f) / speed;
    if (t >= hit.t) return;
    const float end = std::min(hit.t, t + 2.35f/speed);
    for (int i = 0; i < 25 && t < end; ++i) {
        const Vec p = r.o + r.d*t;
        const float distance = rockSdf(p, rock.radii, rock.index);
        if (distance < .0028f) {
            constexpr float e = .006f;
            const Vec n = unit({rockSdf(p + Vec{e,0,0}, rock.radii, rock.index) - rockSdf(p - Vec{e,0,0}, rock.radii, rock.index),
                                rockSdf(p + Vec{0,e,0}, rock.radii, rock.index) - rockSdf(p - Vec{0,e,0}, rock.radii, rock.index),
                                rockSdf(p + Vec{0,0,e}, rock.radii, rock.index) - rockSdf(p - Vec{0,0,e}, rock.radii, rock.index)});
            hit = {t, ray.o + ray.d*t, p, rock.frame.worldDirection(n), Material::basalt, rock.index};
            return;
        }
        t += distance / std::max(.08f, speed * std::min({rock.radii.x,rock.radii.y,rock.radii.z})) * .65f;
    }
}

inline float panelSdf(Vec p, Vec size, float corner) {
    const Vec v = absorb(p) - size + Vec{corner, corner, corner};
    return length({std::max(v.x,0.f), std::max(v.y,0.f), std::max(v.z,0.f)}) +
           std::min(std::max({v.x, v.y, v.z}), 0.f) - corner;
}

inline void intersect(const Panel& panel, Ray ray, Hit& hit) {
    const Ray r = panel.frame.local(ray);
    const Vec inv{1/r.d.x, 1/r.d.y, 1/r.d.z};
    const Vec a = (panel.size - r.o) * inv;
    const Vec b = (Vec{} - panel.size - r.o) * inv;
    float t = std::max({std::min(a.x,b.x), std::min(a.y,b.y), std::min(a.z,b.z)});
    const float end = std::min({hit.t,std::max(a.x,b.x), std::max(a.y,b.y), std::max(a.z,b.z)});
    const float bevel = panel.material == Material::slate ? .065f : .025f;
    for (int i = 0; i < 16 && t <= end; ++i) {
        const Vec p = r.o + r.d*t;
        const float d = panelSdf(p, panel.size, bevel);
        if (d < .001f) {
            constexpr float e = .003f;
            const Vec n = unit({panelSdf(p + Vec{e,0,0}, panel.size, bevel) - panelSdf(p - Vec{e,0,0}, panel.size, bevel),
                                panelSdf(p + Vec{0,e,0}, panel.size, bevel) - panelSdf(p - Vec{0,e,0}, panel.size, bevel),
                                panelSdf(p + Vec{0,0,e}, panel.size, bevel) - panelSdf(p - Vec{0,0,e}, panel.size, bevel)});
            hit = {t, ray.o + ray.d*t, p, panel.frame.worldDirection(n), panel.material, panel.index};
            return;
        }
        t += d;
    }
}

inline void intersect(const Leaf& leaf, Ray ray, Hit& hit) {
    const Ray r = leaf.frame.local(ray);
    const Vec inv{1/leaf.radii.x,1/leaf.radii.y,1/leaf.radii.z};
    const Vec d = r.d * inv;
    const float speed = length(d);
    const Ray stretched{r.o * inv, d / speed};
    const float t = sphereNear(stretched, 1.0f) / speed;
    if (t >= hit.t) return;
    const Vec p = r.o + r.d*t;
    const float bend = .31f * square(p.y / leaf.radii.y);
    if (std::abs(p.x / leaf.radii.x + bend) > 1.08f - .96f*std::abs(p.y / leaf.radii.y)) return;
    const Vec n = unit(p * inv * inv + Vec{p.x < 0 ? -.7f : .7f, 0, 0});
    hit = {t, ray.o + ray.d*t, p * inv, leaf.frame.worldDirection(n), Material::leaf, leaf.index};
}

inline void intersect(const Stem& stem, Ray ray, Hit& hit) {
    const Vec ba = stem.end - stem.start;
    const Vec oa = ray.o - stem.start;
    const float baba = dot(ba, ba);
    const float bard = dot(ba, ray.d), baoa = dot(ba, oa);
    const float rdoa = dot(ray.d, oa), oaoa = dot(oa, oa);
    const float a = baba - bard*bard;
    const float b = baba*rdoa - baoa*bard;
    const float c = baba*oaoa - baoa*baoa - square(stem.radius)*baba;
    const float disc = b*b - a*c;
    if (disc < 0 || a < .0000001f) return;
    const float t = (-b - std::sqrt(disc))/a;
    const float y = baoa + t*bard;
    if (t >= hit.t || y < 0 || y > baba) return;
    const Vec p = ray.o + ray.d*t;
    const Vec n = unit(p - (stem.start + ba*(y/baba)));
    hit = {t, p, ba, n, stem.material, 0};
}

inline void plant(Scene& scene, Vec root, float height, float fan, int leaves, int seed) {
    const auto branch = [&](float t) {
        return root + Vec{fan*t*t, height*t, -.15f*t + .29f*t*t};
    };
    for (int i = 0; i < 5; ++i) {
        const float t = i/5.f, u = (i+1)/5.f;
        scene.stems.push_back({branch(t), branch(u), .023f - .011f*t});
    }
    for (int i = 0; i < leaves; ++i) {
        const float t = .26f + .71f*i/(leaves-1);
        const float side = i%2 ? 1.f : -1.f;
        const float r = random(coords(seed, i, 72));
        const float roll = -side*(.59f + .36f*r);
        const float scale = .89f - .35f*t + .20f*r;
        const Vec axes{(.18f + .10f*r)*scale, (.54f + .21f*r)*scale, .068f};
        Vec start = branch(t);
        const Vec axis{-std::sin(roll),std::cos(roll),0};
        const Vec origin = start + axis*.15f;
        scene.stems.push_back({start, origin, .014f});
        scene.leaves.push_back({Frame(origin + axis*axes.y*.80f, -.55f + 1.6f*r, roll), axes, seed+i});
    }
}

inline void fern(Scene& scene, Vec root, float height, float cant, float width, int seed) {
    const auto spine = [=](float t) {
        return root + Vec{cant*t*t, height*t*(1.38f-.36f*t), .36f*std::sin(t*pi*.7f)};
    };
    for (int i = 0; i < 8; ++i) {
        const float t = i/8.f;
        scene.stems.push_back({spine(t),spine((i+1)/8.f),.019f-.009f*t});
    }
    for (int i = 0; i < 6; ++i) {
        const float r = random(coords(seed,i,87));
        const float t = .20f+i*.128f;
        const float scale = width*(.94f-.69f*t);
        for (int direction : {-1,1}) {
            const float roll = -direction*(1.03f-.41f*t+.24f*r) - .18f*cant*t;
            const Vec axis{-std::sin(roll),std::cos(roll),0};
            const Vec axes{.116f*scale,.468f*scale,.042f};
            scene.leaves.push_back({Frame(spine(t) + axis*axes.y*.84f,
                -.81f + 1.74f*r,roll),axes,seed+i+direction});
        }
    }
}

inline void conservatory(Scene& s, Vec origin) {
    constexpr float width = 1.37f;
    constexpr float height = 2.66f;
    constexpr float rise = 1.69f;
    const Frame frame(origin,-.23f);
    const auto world = [&](Vec p) { return origin + frame.worldDirection(p); };
    const auto rail = [&](Vec a, Vec b, float radius) {
        s.stems.push_back({world(a),world(b),radius,Material::metal});
    };
    for (float d : {-.88f, .08f, .96f}) {
        const float gauge = d > .6f ? .039f : .027f;
        for (float x : {-width,width}) rail({x,.12f,d},{x,height,d},gauge);
        for (int i = 0; i < 14; ++i) {
            const float a = pi*i/14, b = pi*(i+1)/14;
            rail({width*std::cos(a),height+rise*std::sin(a),d},
                 {width*std::cos(b),height+rise*std::sin(b),d}, gauge);
        }
        rail({-width,1.32f,d},{width,1.32f,d},gauge*.63f);
        rail({-width,height,d},{width,height,d},gauge*.68f);
        rail({0,.16f,d},{0,height+rise,d},gauge*.63f);
        s.glass.push_back({Frame(world({0,0,d}),-.23f),width,height,rise,0,
                           d > .6f ? .94f : .47f});
    }
    for (float x : {-width,width}) {
        for (float level : {.15f,1.32f,height}) rail({x,level,-.88f},{x,level,.96f},.030f);
        s.glass.push_back({Frame(world({x,0,.04f}),-.23f+pi*.5f),.91f,height,0,0,.57f});
    }
    rail({0,height+rise,-.88f},{0,height+rise,.96f},.042f);
}

inline Scene makeScene(int theme) {
    Scene s{};
    s.theme = theme;
    if (theme == 0) {
        s.rings = {{Frame({-4.88f,2.35f,-1.0f},-.36f,.07f), 1.77f,.36f,.29f}};
        s.panels = {
            {Frame({-4.96f,.11f,-.98f},-.19f),{2.17f,.13f,.77f},0,Material::slate},
            {Frame({-4.92f,.051f,-.87f},-.19f),{2.37f,.052f,.94f},1,Material::slate}
        };
        s.rocks = {
            {Frame({-3.58f,.21f,.67f},.28f,-.21f),{.83f,.40f,.55f},2},
            {Frame({-4.81f,.13f,1.35f},-.3f,.11f),{.51f,.25f,.44f},3},
            {Frame({-2.77f,.067f,.86f},.25f),{.31f,.13f,.22f},4},
            {Frame({-6.44f,.14f,.11f},.2f,-.12f),{.51f,.32f,.42f},5},
            {Frame({5.32f,.57f,-1.62f},-.42f,.16f),{1.46f,.91f,1.12f},6},
            {Frame({5.94f,.24f,.04f},-.15f,.24f),{.96f,.53f,.62f},7},
            {Frame({4.17f,.19f,.18f},.32f,-.18f),{.93f,.43f,.75f},8},
            {Frame({3.08f,.10f,.37f},-.42f),{.45f,.20f,.33f},9},
            {Frame({6.8f,.10f,.65f},.39f),{.38f,.18f,.42f},10}
        };
        plant(s, {5.33f,.53f,-1.51f}, 2.96f,-.70f, 6, 71);
        plant(s, {5.66f,.35f,-1.62f}, 2.42f,1.24f, 5, 84);
        plant(s, {5.13f,.46f,-1.41f}, 1.80f,-1.27f, 4, 98);
    } else if (theme == 1) {
        s.panels = {
            {Frame({-6.00f,2.28f,-1.49f},-.35f,.037f),{1.52f,2.22f,.16f},0,Material::lacquer},
            {Frame({-4.06f,1.68f,-1.53f},.57f,-.031f),{.74f,1.59f,.12f},1,Material::lacquer},
            {Frame({-7.41f,1.70f,-.03f},.50f,.075f),{.79f,1.65f,.11f},2,Material::lacquer},
            {Frame({5.66f,1.93f,-1.98f},-.33f,-.044f),{.88f,1.89f,.115f},3,Material::lacquer},
            {Frame({6.93f,2.48f,-1.58f},.37f,.025f),{.62f,2.42f,.14f},4,Material::lacquer},
            {Frame({4.72f,1.33f,-1.34f},.54f,.06f),{.59f,1.27f,.094f},5,Material::lacquer},
            {Frame({-5.72f,.091f,-1.29f},-.12f),{2.65f,.10f,.74f},0,Material::slate},
            {Frame({5.76f,.081f,-1.30f},.12f),{2.16f,.092f,.68f},0,Material::slate}
        };
        s.rocks = {
            {Frame({-5.71f,.37f,-.18f},.19f,.24f),{1.51f,.58f,.84f},3},
            {Frame({-4.13f,.19f,.25f},-.35f,.16f),{.86f,.28f,.61f},7},
            {Frame({-3.16f,.08f,.27f},.42f,-.28f),{.41f,.14f,.32f},10},
            {Frame({4.93f,.32f,-.38f},.24f,-.21f),{1.26f,.50f,.74f},12},
            {Frame({6.84f,.49f,-.37f},-.30f,-.21f),{1.25f,.76f,.70f},4},
            {Frame({6.01f,.15f,.20f},.13f,-.26f),{.70f,.28f,.41f},1}
        };
        plant(s, {6.68f,.4f,-.62f}, 1.78f,-.89f,4, 124);
        plant(s, {-6.9f,.30f,.27f}, 1.82f,.66f,4, 64);
    } else {
        const Vec origin{5.46f,.13f,-1.82f};
        conservatory(s,origin);
        s.panels = {
            {Frame(origin + Vec{0,-.014f,.07f},-.23f),{1.54f,.15f,1.06f},0,Material::slate},
            {Frame(origin + Vec{0,-.087f,.07f},-.23f),{1.66f,.07f,1.14f},1,Material::slate},
            {Frame({-5.57f,.093f,-1.08f},.26f),{1.79f,.12f,.65f},0,Material::slate}
        };
        s.rocks = {
            {Frame({-5.87f,.27f,-1.f},.38f,.18f),{1.51f,.56f,.79f},6},
            {Frame({-4.36f,.19f,-.31f},.19f,-.16f),{.98f,.36f,.68f},9},
            {Frame({-6.59f,.13f,.12f},.15f),{.49f,.28f,.54f},2},
            {Frame({-3.37f,.08f,.12f},.4f,.26f),{.45f,.15f,.34f},4},
            {Frame({5.38f,.42f,-1.48f},.25f,.29f),{.95f,.34f,.64f},10},
            {Frame({4.71f,.42f,-1.82f},.37f,.13f),{.49f,.28f,.42f},15},
            {Frame({6.11f,.40f,-1.62f},.38f,-.26f),{.55f,.23f,.38f},8},
            {Frame({4.09f,.13f,-.53f},.22f,.25f),{.58f,.24f,.47f},6},
            {Frame({6.68f,.11f,-.13f},.54f,-.11f),{.62f,.28f,.38f},2}
        };
        const auto pane = [&](Vec base, float a, float w, float h, float slope) {
            const Frame frame(base,a);
            const auto point = [&](float x, float y) { return base+frame.worldDirection({x,y,0}); };
            s.glass.push_back({frame,w,h,0,slope,.76f});
            s.stems.push_back({point(-w,0),point(-w,h-slope*w),.038f,Material::metal});
            s.stems.push_back({point(w,0),point(w,h+slope*w),.028f,Material::metal});
            s.stems.push_back({point(-w,h-slope*w),point(w,h+slope*w),.029f,Material::metal});
        };
        pane({-6.32f,.19f,-1.69f},-.31f,.85f,3.10f,-.44f);
        pane({-4.90f,.18f,-1.28f},.43f,.83f,2.74f,-.53f);
        fern(s,{-5.44f,.50f,-1.05f},2.9f,-.68f,1.11f,65);
        fern(s,{-5.82f,.48f,-.55f},2.24f,-1.21f,.87f,58);
        fern(s,{-4.92f,.38f,-.29f},2.11f,1.06f,.92f,89);
        fern(s,{-5.12f,.39f,-.10f},1.51f,-.50f,.82f,72);
        fern(s,{5.26f,.52f,-1.55f},2.88f,-.69f,1.03f,22);
        fern(s,{5.55f,.60f,-1.53f},2.37f,.78f,.93f,49);
        plant(s,{5.38f,.53f,-1.34f},1.73f,-.58f,4,310);
        plant(s,{5.97f,.42f,-1.45f},1.79f,.46f,4,270);
    }
    return s;
}

struct Mark { Vec ink; char glyph; };

inline char stroke(float x, float up, float density) {
    const float u = std::abs(up);
    const float v = std::abs(x);
    if (u > 2.3f*v) return density > .80f ? 'I' : '|';
    if (v > 2.3f*u) return density > .80f ? '=' : '-';
    return up*x >= 0 ? '/' : '\\';
}

inline float crackle(float u, float v) {
    const int ix = int(std::floor(u)), iy = int(std::floor(v));
    float nearest = 2.f, next = 2.f;
    for (int j = -1; j <= 1; ++j) {
        for (int i = -1; i <= 1; ++i) {
            const auto key = coords(ix+i,iy+j,15);
            const float a = ix+i+.13f+.75f*random(key) - u;
            const float b = iy+j+.13f+.75f*random(key+17) - v;
            const float d = a*a + b*b;
            if (d < nearest) { next = nearest; nearest = d; }
            else if (d < next) next = d;
        }
    }
    return 1.f - smooth(.008f,.066f,next-nearest);
}

inline Mark porcelain(const Scene& s, const Hit& hit, Vec eye, Vec key, float speck) {
    const Vec p = hit.local, n = hit.normal;
    const auto& ring = s.rings.front();
    const float theta = std::atan2(p.y,p.x), radial = std::hypot(p.x,p.y)-ring.radius;
    const float stain = grain(p.x*2.2f + p.z*3, p.y*2.7f, 120);
    const float oxide = wave(theta*6 + .8f*stain) *
        bell((radial-.236f-.021f*std::sin(theta*16))/.113f);
    const float veins = .56f*crackle(11*p.x+9*p.z,13*p.y) *
        smooth(.27f,.65f,grain(p.x*2,p.y*2,23));
    const float clay = bell((std::abs(radial)-.286f)/.094f) *
        smooth(.21f,.287f,std::abs(p.z));
    const float lip = bell((radial+.195f)/.024f)*smooth(.21f,.285f,p.z);
    const float sun = clamp(dot(n,key));
    const float spec = std::pow(clamp(dot(n,unit(key + eye))),24.f);
    const float pearl = std::pow(clamp(dot(n,unit(Vec{.38f,.53f,.75f} + eye))), 9.f);
    const float shade = .29f + .68f*sun + .22f*pearl + .10f*smooth(-1.52f,1.68f,p.y);
    Vec glaze = blend({.25f,.423f,.393f},{.62f,.78f,.680f},stain*.72f+.09f);
    glaze = blend(glaze,{.69f,.52f,.312f},.42f*oxide);
    glaze = blend(glaze,{.64f,.69f,.54f},.49f*clay);
    glaze = glaze*(1.f-.53f*veins) + Vec{.14f,.18f,.12f}*lip;
    Vec c = glaze*shade + Vec{.47f,.59f,.51f}*spec*.33f +
         Vec{.16f,.23f,.22f}*pearl*.49f;
    c = c * (.94f + .12f*speck);
    char glyph = stroke(-p.y,p.x,shade);
    if (speck < .18f || veins > .16f) glyph = ':';
    if (speck > .83f) glyph = shade > .69f ? '+' : '.';
    if (lip > .66f || clay > .74f) glyph = stroke(-p.y,p.x,1);

    // A repair tracks the fracture around the glaze, including the inner bevel.
    const float seam = -2.45f + .22f*radial + .082f*p.z +
        .017f*std::sin(24*radial+5*p.z) + .015f*noise(radial*31,p.z*20,51);
    const float scar = (theta-seam)*ring.radius;
    const float fork = scar - .32f*(radial-.045f) -
        .019f*std::sin(radial*21+p.z*5);
    const float second = (theta-.61f+.23f*radial-.10f*p.z)*ring.radius -
        .018f*std::sin(29*radial+12*p.z);
    const float main = .90f*bell(scar/(.021f+.008f*stain));
    const float branch = .56f*bell(fork/.019f)*smooth(.058f,.12f,radial)*
        (1.f-smooth(.217f,.284f,radial));
    const float thin = .52f*bell(second/.019f)*(1.f-smooth(.12f,.34f,radial));
    const float gold = clamp(main+branch+thin);
    c = c*(1.f-.24f*bell(scar/.052f));
    const Vec metal = Vec{.59f,.414f,.163f}*(.69f+.35f*sun) +
         Vec{.16f,.137f,.069f}*(.19f+.81f*spec);
    c = blend(c, metal, gold);
    if (gold > .31f) glyph = stroke(p.x,p.y,gold);
    return {c,glyph};
}

inline Mark basalt(const Scene& s, const Hit& hit, Vec eye, Vec key, float speck) {
    const Vec p = hit.local;
    const float seed = float(hit.index);
    const float shale = p.y + .18f*p.x + .12f*p.z + .034f*std::sin(p.x*4 + seed) +
        .026f*noise(p.x*4+p.z*3,p.y*7,hit.index);
    const float split = grain(5*p.x+4*p.z,11*shale,hit.index+6);
    const float layering = std::sin(shale*25 + 5.2f*split)*.15f +
        std::sin(shale*56 + 4.1f*split)*.11f;
    const float mica = std::pow(wave(shale*62 + 2.6f*split),13.f) *
        smooth(.41f,.67f,split);
    const float mottling = grain(p.x*7+p.z*9, p.y*12,hit.index+18);
    const float sun = clamp(dot(hit.normal,key));
    const float top = smooth(-.10f,.63f,hit.normal.y);
    const float spec = std::pow(clamp(dot(hit.normal,unit(key+eye))),13.f);
    const Vec base = s.theme == 0 ? Vec{.183f,.232f,.246f} :
        s.theme == 1 ? Vec{.18f,.145f,.132f} : Vec{.164f,.245f,.237f};
    const Vec fleck = s.theme == 0 ? Vec{.28f,.36f,.275f} :
        s.theme == 1 ? Vec{.33f,.264f,.198f} : Vec{.255f,.373f,.299f};
    const Vec cool = s.theme == 0 ? Vec{.105f,.187f,.223f} : Vec{.142f,.155f,.18f};
    Vec c = blend(base,fleck,mottling*.49f+.30f*mica)*(.46f+.44f*sun+.32f*top+layering) +
        cool*(.10f+.25f*spec);
    c = c*(.73f+.27f*smooth(.0f,.39f,hit.p.y))*(.972f+.055f*speck);
    if (mica > .51f && speck > .18f) return {c*1.25f,'_'};
    const bool lamina = layering > .039f;
    const char glyph = lamina ? (speck > .27f ? '/' : '.') :
        speck > .93f ? 'o' : speck > .57f ? '.' : ':';
    return {c,glyph};
}

inline float hill(float x, float center, float width, float height) {
    return height * bell((x-center)/width);
}

inline Mark lacquer(const Scene& s, const Hit& hit, Vec eye, Vec key, float speck) {
    const Panel& panel = s.panels.at(std::size_t(hit.index));
    const Vec p = hit.local, size = panel.size;
    const Vec localNormal = panel.frame.direction(hit.normal);
    const float side = std::abs(localNormal.x);
    const float u = (p.x / size.x + 1) * .5f;
    const float v = (p.y / size.y + 1) * .5f;
    const float lacquerGrain = grain(p.x*66,p.y*.92f,hit.index+123);
    const float mottle = grain(p.x*3.6f,p.y*4.1f,hit.index+18);
    const float fill = bell((u-.34f)/.64f) * bell((v-.68f)/.50f);
    const float strip = bell((u-.11f-.077f*v)/.143f)*bell((v-.60f)/.48f);
    const float apron = smooth(.01f,.32f,v);
    const float diag = wave(p.x*22 - p.y*2.2f + mottle*4);
    Vec red = blend({.107f,.043f,.044f},{.64f,.169f,.093f},fill*.74f+strip*.22f);
    red = red*(.77f+.23f*lacquerGrain+.20f*mottle)*(.55f+.45f*apron);
    red = red*(1.f-.11f*diag*diag);
    const float sun = clamp(dot(hit.normal,key));
    const float sheen = std::pow(clamp(dot(hit.normal, unit(eye + Vec{-.55f,.16f,.51f}))),14.f);
    const float rim = std::min(size.x-std::abs(p.x),size.y-std::abs(p.y));
    const float ebon = 1.f-smooth(.034f,.098f,rim);
    const float inlay = bell((rim-.095f)/.022f)*(.45f+.55f*grain(p.x*20,p.y*22,68));
    const bool right = hit.index >= 3;
    if (right) red = blend(red,{.16f,.099f,.075f},.34f);
    const float glow = bell((u-.31f-.18f*v)/.218f)*bell((v-.59f)/.47f);
    red = red*(.54f+.43f*sun) + Vec{.38f,.205f,.084f}*(sheen*.43f+.27f*glow);
    red = blend(red,{.087f,.062f,.058f},ebon*.77f);
    red = red + Vec{.21f,.125f,.066f}*inlay*(.59f+.41f*sun);
    red = blend(red,{.076f,.044f,.042f},side*.68f);

    // Low-relief lacquer combing and a fragment of a gold-leaf mountain print.
    // The landscape sits in the lower section, interrupted by the panel joins.
    const float x = hit.p.x * .61f;
    const float y = hit.p.y;
    const float motif = right ? hill(x,3.2f,.32f,.29f) + hill(x,3.8f,.45f,.58f)
                              : hill(x,-4.0f,.53f,.64f) + hill(x,-3.1f,.33f,.42f);
    const float lineY = 1.20f + 1.40f*motif + .14f*std::sin(x*1.9f) -
        .08f*std::cos(x*6.5f) + .018f*std::sin(x*46 + mottle);
    const float tear = .31f + .69f*smooth(.16f,.67f,grain(p.x*23,p.y*15,73));
    const float ridge = bell((y-lineY)/.038f) +
        .53f*bell((y-lineY+.084f)/.019f) +
        .49f*bell((y-lineY+(.19f+.043f*std::sin(x*8)))/.020f);
    const float foothill = .65f*bell((y-lineY*.54f-.11f)/.030f) +
        .45f*bell((y-lineY*.45f-.17f)/.017f);
    const float lowerFoil = smooth(lineY-.39f,lineY-.08f,y)*(1.f-smooth(lineY-.04f,lineY+.016f,y));
    red = blend(red,{.104f,.061f,.051f},.42f*lowerFoil);
    const float filings = .22f+.37f*noise(p.x*51,p.y*39,44) + .41f*smooth(.83f,.999f,speck);
    red = red + Vec{.20f,.133f,.045f}*lowerFoil*.62f*filings;
    const float floorLine = p.y < -.74f ? .33f*std::pow(wave(p.y*95),16.f) : 0.f;
    const float ink = clamp((ridge+foothill)*tear+floorLine);
    const float cloudOffset = right ? .57f : -.75f;
    const float cloudX = (p.x-cloudOffset) / size.x;
    const float lone = right ? .54f : .76f;
    const float swirl = 2*cloudX+.29f;
    const float coil = bell((v-lone-.022f*std::sin(9.4f*swirl)-
         .016f*std::cos(3.21f*swirl))/.0088f) * bell(swirl/.48f);
    const float wake = .81f*bell((v-lone+.038f-.012f*std::sin(8.6f*swirl+.64f))/.0069f) *
         bell((swirl-.23f)/.57f);
    const float cloud = (hit.index == 0 || hit.index == 4) ? clamp(coil + wake) : 0.f;
    const float gold = clamp(ink + .52f*cloud*tear) *
         smooth(.10f,.19f,rim)*(1.f-side)*(.67f+.33f*sheen);
    Vec c = red + Vec{.53f,.367f,.151f}*gold*.90f;
    c = c*(.961f+.075f*speck);
    if (gold > .21f) return {c, speck < .35f ? '_' : '-'};
    if (ebon > .3f || inlay > .5f) return {c, rim == size.y-std::abs(p.y) ? '_' : '|'};
    return {c, speck < .14f ? '.' : speck > .88f ? ':' : '|' };
}

inline Mark slate(const Scene& s, const Hit& hit, Vec key, float speck) {
    const Vec p = hit.local;
    const float sun = clamp(dot(hit.normal,key));
    const float graininess = grain(p.x*19 + p.z*6,p.z*20+p.y*33,123);
    const float top = smooth(.13f,.85f,hit.normal.y);
    const float layers = wave(p.y*93+graininess*4);
    const Panel& panel = s.panels.at(std::size_t(hit.index));
    const float edge = std::abs(panel.size.y-std::abs(p.y));
    const float trim = .71f*bell((edge-.061f)/.020f);
    const Vec tone = s.theme == 0 ? Vec{.18f,.235f,.228f} :
        s.theme == 1 ? Vec{.234f,.173f,.133f} : Vec{.21f,.27f,.24f};
    const Vec gild = s.theme == 0 ? Vec{.247f,.304f,.267f} :
        s.theme == 1 ? Vec{.357f,.218f,.093f} : Vec{.32f,.332f,.191f};
    const float shade = .54f+.26f*sun+.23f*graininess+.14f*top;
    Vec c = tone*shade*(.91f+.10f*layers) + gild*trim*.39f;
    return {c, top > .6f ? (speck > .57f ? ':' : '.') : (layers > .54f ? '=' : '-')};
}

inline Mark leaf(const Scene& s, const Hit& hit, Vec eye, Vec key, float speck) {
    const Vec p = hit.local;
    const float curve = p.x + .31f*square(p.y);
    const float scar = bell(curve/.058f);
    const float secondary = std::pow(wave((p.y + .66f*std::abs(curve))*23),18);
    const float surface = grain((p.x+.027f*hit.index)*3,p.y*4,42);
    const float sun = clamp(dot(hit.normal,key));
    const float halo = std::pow(clamp(dot(hit.normal,eye)),4.f);
    const Vec base = s.theme == 0 ? Vec{.13f,.32f,.234f} :
        s.theme == 1 ? Vec{.232f,.281f,.137f} : Vec{.184f,.393f,.188f};
    const Vec gleam = s.theme == 0 ? Vec{.33f,.45f,.246f} :
        s.theme == 1 ? Vec{.383f,.316f,.132f} : Vec{.456f,.608f,.242f};
    Vec c = blend(base,gleam,clamp(.27f*surface+.35f*scar+.16f*secondary)) *
        (.43f+.47f*sun+.30f*halo);
    c = c*(.94f+.11f*speck);
    return {c, scar > .50f ? '|' : speck < .2f ? '.' : secondary > .37f ? '/' : ':'};
}

inline Vec waterTone(const Scene& s, float x, float y) {
    const float left = bell((x-.140f)/.240f);
    const float right = bell((x-.830f)/.216f);
    const float overhead = bell((y-.065f)/.28f);
    const float dim = smooth(.17f,.58f,y);
    if (s.theme == 0) {
        return Vec{.063f,.116f,.142f} +
            Vec{.067f,.129f,.115f}*(overhead*.72f+.58f*left+.42f*right)*(1-.44f*dim) +
            Vec{.014f,.033f,.023f}*(grain(x*3.1f,y*4.2f,231)-.24f);
    }
    if (s.theme == 2) {
        return Vec{.067f,.103f,.143f} +
            Vec{.068f,.124f,.163f}*(.81f*overhead + .34f*left + .48f*right)*(1-.48f*dim) +
            Vec{.033f,.027f,.010f}*bell((y-.69f)/.23f)*(left+.64f*right);
    }
    return Vec{.073f,.083f,.110f} +
        Vec{.118f,.056f,.030f}*(overhead*.25f+.92f*left+.53f*right)*(1-.42f*dim) +
        Vec{.024f,.043f,.055f}*(.35f*overhead + .38f*right) +
        Vec{.017f,.016f,.014f}*(grain(x*4.7f,y*3,263)-.24f);
}

inline Mark wall(const Scene& s, float x, float y, float z, float speck) {
    const Vec base = waterTone(s,x,y);
    const float mouth = bell((x-(s.theme == 0 ? .19f : .12f))/.23f);
    const float beam = .85f+.15f*grain(x*9,y*6,14);
    const float rayLights = bell((x-.10f-.19f*y)/.012f) +
        .5f*bell((x-.16f-.19f*y)/.027f) + .25f*bell((x-.22f-.17f*y)/.048f);
    const float light = (1.f-smooth(.04f,.37f,y))*mouth*beam;
    const float fog = bell((y-.68f)/.253f)*(.18f+.25f*mouth);
    const float studioBounce = .55f*bell((x-.22f)/.167f)*bell((y-.46f)/.22f) +
        .51f*bell((x-.83f)/.128f)*bell((y-.59f)/.24f);
    const Vec lightColor = s.theme == 0 ? Vec{.033f,.061f,.050f} :
        s.theme == 1 ? Vec{.077f,.044f,.022f} : Vec{.048f,.073f,.105f};
    Vec c = base + lightColor*(light*(.42f+.51f*rayLights) + fog*.77f + studioBounce*.82f);
    const float shadow = .69f+.31f*bell((z+4.65f)/7.7f);
    c = c*shadow*(.982f+.03f*speck);
    char glyph = ' ';
    const float quiet = bell((x-.50f)/.31f)*bell((y-.46f)/.27f);
    const float density = (.15f + .07f*light + .04f*fog)*(1.f-.81f*quiet);
    if (speck < density) glyph = speck < .45f*density ? '.' : '\'';
    return {c,glyph};
}

inline Mark metal(const Hit& hit, Vec eye, Vec key) {
    const float sun = clamp(dot(hit.normal,key));
    const float glow = std::pow(clamp(dot(hit.normal,unit(eye+key))),8);
    const Vec body = blend({.104f,.118f,.099f},{.434f,.413f,.246f},.54f*sun+.33f*glow);
    return {body + Vec{.26f,.27f,.179f}*glow, stroke(hit.local.x,hit.local.y,sun)};
}

inline Mark glass(const Scene& s, Ray ray, float depth, Mark base, float speck) {
    float glint = 0;
    Vec haze{};
    float transmission = 1;
    char accent = base.glyph;
    for (const Glass& pane : s.glass) {
        const Ray local = pane.frame.local(ray);
        const float t = -local.o.z/local.d.z;
        if (t >= depth || t <= 0) continue;
        const Vec p = local.o + local.d*t;
        const float u = p.x/pane.width;
        if (std::abs(u) > 1.f || p.y < .13f) continue;
        const float top = pane.spring + pane.rise*std::sqrt(std::max(0.f,1.f-u*u)) +
            pane.slope*p.x;
        if (p.y > top) continue;
        const float edge = std::min(pane.width-std::abs(p.x),top-p.y);
        const float cloud = grain(p.x*1.49f,p.y*2.23f,88);
        const float gloss = .27f+.73f*std::pow(1.f-std::abs(local.d.z),2);
        const float bend = p.x + p.y*.178f + .03f*std::cos(p.y*4.2f);
        const float scattered = bell((bend-.53f)/.244f)*bell((p.y-2.68f)/1.53f);
        const float bevel = .57f*bell((edge-.059f)/.028f) *
            (.28f+.72f*noise(p.x*12,p.y*4,321));
        const float streak = .58f*bell((bend-.65f)/.062f)*smooth(.30f,.76f,cloud) +
            .49f*bell((bend+.61f)/.039f)*bell((p.y-2.4f)/1.06f)*cloud;
        const float coated = gloss*pane.strength;
        transmission *= 1.f - (.066f+.051f*cloud)*pane.strength;
        haze = haze + Vec{.069f,.158f,.196f}*(.52f*scattered+.43f*coated+.22f*cloud)*pane.strength;
        const float reflection = (bevel*.81f+streak)*pane.strength;
        if (reflection > glint) {
            const bool border = bevel > streak;
            accent = border ? (top-p.y < pane.width-std::abs(p.x) ?
                      stroke(1,pane.slope-pane.rise*u/(pane.width*std::sqrt(std::max(.01f,1-u*u))),1) : '|')
                      : speck < .16f ? '.' : '/';
            glint = reflection;
        }
        haze = haze + Vec{.192f,.337f,.365f}*reflection;
    }
    return {base.ink*transmission + haze, glint > .103f ? accent : base.glyph};
}

inline Vec floorReflection(const Scene& scene, Vec p, float pool, float swirl) {
    if (p.z < -.4f || pool < .12f) return {};
    const Vec down = unit(p-scene.camera.eye);
    const Vec bounce = unit({down.x+.02f*(swirl-.51f),
        -down.y+.019f*std::sin(p.z*29+p.x*2.2f),down.z});
    const Ray ray{p + Vec{0,.004f,0},bounce};
    Hit hit{7.f};
    for (const auto& ring : scene.rings) intersect(ring,ray,hit);
    for (const auto& panel : scene.panels) intersect(panel,ray,hit);
    for (const auto& rock : scene.rocks) intersect(rock,ray,hit);
    if (hit.t >= 7.f) return {};
    Vec tone{.037f,.057f,.062f};
    if (hit.material == Material::porcelain) tone = {.122f,.223f,.167f};
    if (hit.material == Material::lacquer) tone = {.153f,.065f,.027f};
    return tone*(.19f+.26f*pool)*bell((p.z-.53f)/2.6f);
}

inline Mark floor(const Scene& s, Vec p, float x, float y, float speck) {
    Vec washA, washB;
    if (s.theme == 0) {
        washA = {.177f,.220f,.193f};
        washB = {.087f,.132f,.145f};
    } else if (s.theme == 1) {
        washA = {.234f,.166f,.123f};
        washB = {.092f,.108f,.123f};
    } else {
        washA = {.187f,.238f,.224f};
        washB = {.095f,.139f,.177f};
    }
    const float pools = .68f*bell((p.x+4.8f)/3.35f)*bell((p.z-.68f)/3.19f) +
        .58f*bell((p.x-5.25f)/2.77f)*bell((p.z-.01f)/2.52f);
    const float distance = smooth(-4.9f,-1.2f,p.z);
    const float farTexture = .015f+.97f*smooth(-4.65f,-.35f,p.z);
    const float graininess = grain(p.x*15.3f,p.z*17.2f,201);
    const float cobble = noise(p.x*10.6f,p.z*11.2f,89);
    const float swirl = grain(p.x*.84f,p.z*1.3f,26);
    const float sandWave = p.z + .105f*std::sin(p.x*1.15f) + .12f*swirl +
        .011f*std::cos(p.x*12);
    const float sand = wave(sandWave * 26);
    const float rib = (sand-.48f)*farTexture;
    const float basin = noise(p.x*1.5f,p.z*1.5f,12);
    const float softNoise = 1.f + .32f*(swirl-.54f) + .19f*(basin-.5f);

    float occlusion = 1.f;
    for (const Rock& rock : s.rocks) {
        const Vec d = p-rock.frame.center;
        const float w = .28f+.59f*rock.radii.y;
        if (std::abs(d.x) > rock.radii.x+2.8f*w || std::abs(d.z) > rock.radii.z+2.8f*w) continue;
        const float shadow = bell((d.x-.17f*rock.radii.y)/(rock.radii.x+w)) *
            bell((d.z+.15f*rock.radii.y)/(rock.radii.z+w));
        occlusion *= 1.f-.38f*shadow;
    }
    for (const auto& panel : s.panels) {
        const Vec in = panel.frame.local(p);
        const float shade = bell(in.x/(.17f+panel.size.x)) *
            bell((in.z+.12f)/(.39f+panel.size.z));
        occlusion *= 1.f - .24f*shade;
    }

    Vec c = blend(washB,washA,clamp(pools)*.74f)*softNoise;
    c = c*(occlusion + farTexture*(.19f*(graininess-.5f)+.16f*(cobble-.5f)) +
        .14f*rib*pools);
    const float reflection = .55f*bell((p.x+5.35f)/2.2f)*bell((p.z+1.38f)/1.14f) +
        .35f*bell((p.x-5.31f)/2.55f)*bell((p.z+.39f)/1.29f);
    c = c + washA*reflection*occlusion*(.20f+.26f*pools);
    c = c + floorReflection(s,p,pools,swirl);
    const Mark distant = wall(s,x,y,-4.75f,speck);
    c = blend(distant.ink,c,distance);
    const float grit = smooth(.62f,.90f,cobble)*smooth(.36f,.81f,graininess)*farTexture;
    c = c*(.966f+.19f*grit + .09f*speck);
    if (grit > .35f && speck > .75f) return {c*1.22f, 'o'};
    if (sand > .82f && pools > .30f && distance > .48f && speck < .7f) return {c*1.03f,'-'};
    if (speck > distance) return {c, distant.glyph};
    return {c, speck < .38f ? ' ' : speck < .59f ? '.' : speck < .75f ? ':' : speck < .87f ? '\'' : '-'};
}

inline Mark surface(const Scene& s, Vec p, float x, float y, float speck) {
    const float refraction = grain(p.x*.61f,p.z*2.01f,183);
    const float bend = p.z + .19f*refraction + .31f*std::sin(p.x*1.18f+.29f*p.z) +
        .062f*std::sin(3.1f*p.x+1.1f*p.z);
    const float r = wave(bend * 19 + .41f*std::sin(p.z*1.7f + p.x*2.3f));
    const float cross = wave(bend * 9.1f - .37f*p.x + .49f*std::cos(p.x*1.3f));
    const float meander = grain(p.x*1.1f,p.z*3.7f,16);
    const float crest = std::pow(r,13.f) * (.25f+.75f*cross) *
        smooth(.23f,.65f,meander);
    const float key = .79f*bell((p.x+4.7f)/3.1f)+.49f*bell((p.x-4.0f)/3.56f);
    const float blue = .46f*bell((p.x-.93f)/4.8f);
    const float depth = smooth(-4.70f,-2.12f,p.z);
    const float line = bell((p.z+4.56f)/.15f);
    const Mark distant = wall(s,x,y,-4.75f,speck);
    const Vec base = distant.ink;
    const Vec amber{.39f,.218f,.119f}, mint{.189f,.341f,.33f};
    const Vec light = s.theme == 0 ? mint : s.theme == 1 ? amber : Vec{.149f,.279f,.410f};
    Vec c = base - light*((.12f+.12f*cross)*depth) +
        light*((.30f*key+(.11f+.16f*cross)*blue)*depth+.077f*line*key) +
        light*(crest*key*(.19f+.48f*depth));
    c = c*(.987f+.027f*speck);
    char mark = distant.glyph;
    if (crest*key*depth > .19f) mark = speck > .81f ? '=' : '_';
    if (depth > .41f && speck < .29f) mark = '-';
    return {c, mark};
}

inline Mark cell(const Scene& s, float x, float y, float speck, unsigned char *type) {
    const Ray ray = s.camera.ray(x,y);
    constexpr float back = -4.75f, water = 6.55f;
    const float wallAt = (back-ray.o.z)/ray.d.z;
    const float flatAt = ray.d.y < 0.f ? -ray.o.y/ray.d.y : (water-ray.o.y)/ray.d.y;
    const float depth = std::min(wallAt,flatAt);
    Hit hit{depth};
    for (const Ring& ring : s.rings) intersect(ring,ray,hit);
    for (const Panel& panel : s.panels) intersect(panel,ray,hit);
    for (const Rock& rock : s.rocks) intersect(rock,ray,hit);
    for (const Leaf& leaf : s.leaves) intersect(leaf,ray,hit);
    for (const Stem& stem : s.stems) intersect(stem,ray,hit);
    Mark m;
    if (hit.t == depth) {
        if(type)*type=wallAt<flatAt?0:ray.d.y<0?1:2;
        const Vec p = ray.o+ray.d*flatAt;
        m = wallAt < flatAt ? wall(s,x,y,back,speck)
                            : ray.d.y < 0.f ? floor(s,p,x,y,speck) : surface(s,p,x,y,speck);
    } else {
        if(type)*type=unsigned(hit.material)+3;
        const Vec eye = ray.d * -1.f;
        const Vec key = unit(s.theme == 0 ? Vec{-.52f,.79f,.51f} :
            s.theme == 1 ? Vec{-.49f,.74f,.60f} : Vec{.50f,.73f,.46f});
        switch (hit.material) {
            case Material::porcelain: m = porcelain(s,hit,eye,key,speck); break;
            case Material::basalt: m = basalt(s,hit,eye,key,speck); break;
            case Material::lacquer: m = lacquer(s,hit,eye,key,speck); break;
            case Material::slate: m = slate(s,hit,key,speck); break;
            case Material::leaf: m = leaf(s,hit,eye,key,speck); break;
            case Material::stem: m = {{.12f,.18f,.113f}, stroke(hit.local.x,hit.local.y,0)}; break;
            case Material::metal: m = metal(hit,eye,key); break;
        }
        m.ink = blend(m.ink,waterTone(s,x,y), .10f + .11f*smooth(9.6f,16.3f,hit.t));
    }
    return s.glass.empty() ? m : glass(s,ray,hit.t,m,speck);
}

inline unsigned char channel(float c) {
    return static_cast<unsigned char>(clamp(c)*255.f+.5f);
}

} // namespace detail

// Each cell is [red, green, blue, ASCII - 32], in top-to-bottom row order.
// The last byte is a glyph index, with no alpha blending implied.
inline void paint(int theme, int w, int h, unsigned char *dst, unsigned char *type=nullptr) {
    if (dst == nullptr || w <= 0 || h <= 0) return;
    const auto scene = detail::makeScene(theme >= 0 && theme <= 2 ? theme : 0);
    for (int i = 0; i < h; ++i) {
        const float y = (i+.5f)/h;
        for (int j = 0; j < w; ++j) {
            const float x = (j+.5f)/w;
            const float speck = detail::random(detail::coords(j,i,324));
            const auto cell = detail::cell(scene,x,y,speck,type?type+i*w+j:nullptr);
            unsigned char* p = dst + (std::size_t(i)*w+j)*4;
            p[0] = detail::channel(cell.ink.x);
            p[1] = detail::channel(cell.ink.y);
            p[2] = detail::channel(cell.ink.z);
            p[3] = static_cast<unsigned char>(cell.glyph - 32);
        }
    }
}
} // namespace atelier
