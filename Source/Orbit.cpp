#include "Scene.hpp"

namespace {
constexpr float pi = 3.14159265358979323846f, tau = 2*pi;
constexpr float critical = 5.196152423f; // apparent shadow radius in units GM/c^2
float unit(float a) { return std::clamp(a,0.f,1.f); }
float smooth(float a,float b,float x) {
    float f=unit((x-a)/(b-a));
    return f*f*(3-2*f);
}
float gaussian(float x) { return expf(-x*x); }
uint32_t hash(uint32_t i) {
    i^=i>>16; i*=0x7feb352dU; i^=i>>15; i*=0x846ca68bU;
    return i^(i>>16);
}
float random01(uint32_t i) { return (hash(i)>>8)*(1.f/16777216); }

// Backward light ray in the plane through the eye, the cell and the centre.
// Integrate u = M/r against the swept angle with u'' = 3u^2 - u.
// Rays that escape or enter the horizon have no more visible intersections.
struct Ray {
    float u=0, v, phi=0;
    explicit Ray(float b):v(1.f/b){}
    static float acc(float u) { return u*(3*u-1); }
    bool advance(float goal) {
        int steps=int(ceilf((goal-phi)*24));
        float h=(goal-phi)/steps;
        for(int i=0;i<steps;i++) {
            float a1=acc(u), v2=v+.5f*h*a1, a2=acc(u+.5f*h*v);
            float v3=v+.5f*h*a2, a3=acc(u+.5f*h*v2);
            float v4=v+h*a3, a4=acc(u+h*v3);
            u+=h/6*(v+2*(v2+v3)+v4);
            v+=h/6*(a1+2*(a2+a3)+a4);
            if(u<=0 || u>=.5f) return false;
        }
        phi=goal;
        return true;
    }
};

// Coherent spirals in disc coordinates. Integer phase multipliers let all
// bands meet at the loop boundary without snapping or reversing direction.
float fibres(float r,float az,float t) {
    float l=logf(r/6.f);
    float slow=az+t, fast=az+2*t;
    float a=slow+smooth(17,7,r)*.4f*sinf(fast);
    float w=1.6f*l+.26f*sinf(2*a-3*l)+.14f*sinf(3*fast-2*l);
    float fil=18*l+.86f*sinf(a*3-5*l)+.35f*sinf(7*az+9*t+4*l);
    float strand=.5f+.5f*sinf(fil+.5f*sinf(2*a));
    float fine=.5f+.5f*sinf(39*l+1.4f*sinf(5*az+7*t-6*l)+.65f*sinf(2*a));
    float flowing=.5f+.5f*cosf(3*a-6*w);
    float glint=.5f+.5f*cosf(8*az+11*t-19*l+.4f*sinf(fil));
    float knot=std::max(0.f,cosf(2*fast+9*l));
    return (.20f+1.75f*strand*strand*strand*strand+.47f*fine*fine*fine+.20f*glint+.31f*knot*knot)*(.64f+.63f*flowing);
}

// Every printable mark has ONE grey value. In particular it is impossible
// for a cell to brighten, dim or flash without changing its ASCII character.
struct Tone { char symbol; float value; };
constexpr Tone tones[] = {
    {' ',0}, {'.',.31f}, {',',.36f}, {':',.39f}, {'\'',.43f}, {'-',.44f},
    {';',.46f}, {'~',.49f}, {'/',.52f}, {'+',.55f}, {'=',.58f}, {'!',.61f},
    {'<',.63f}, {'>',.66f}, {'?',.68f}, {'1',.71f}, {'*',.74f}, {'[',.76f},
    {']',.77f}, {'7',.79f}, {'{',.81f}, {'}',.83f}, {'x',.85f}, {'0',.86f},
    {'X',.88f}, {'O',.9f}, {'K',.91f}, {'&',.93f}, {'8',.94f}, {'%',.96f},
    {'N',.97f}, {'W',.98f}, {'M',.99f}, {'#',1.f}, {'@',1.f}
};
constexpr int lastTone=int(sizeof(tones)/sizeof(Tone))-1;
}

void Orbit::trace(float width,std::vector<Glyph>& grid) {
    canvas=width;
    for(auto &f:frames) f.clear();
    const float radius=std::min(193.f,width*.245f);
    const float tilt=-.10472f, c=cosf(tilt), s=sinf(tilt);
    const float elevation=.105f, ce=cosf(elevation), se=sinf(elevation);
    const float pitch=std::min(1.f,radius/158.f);
    const float stepX=6.f*pitch, stepY=10.f*pitch, size=9.65f*pitch;
    int nx=int(ceilf(width/stepX)), ny=int(ceilf(1080.f/stepY));
    cells.clear(); grid.clear(); cells.reserve(nx*ny); grid.reserve(nx*ny);
    for(int row=0;row<ny;row++) for(int col=0;col<nx;col++) {
        float gx=(col+.5f-nx*.5f)*stepX+width*.5f;
        float gy=(row+.5f-ny*.5f)*stepY+540;
        float x=(gx-width*.5f)/radius, y=(gy-532)/radius;
        float X=x*c+y*s, Y=-x*s+y*c;
        float d=std::max(.00001f,hypotf(X,Y));
        float ex=X/d,ey=Y/d;
        Cell cell={};
        cell.seed=hash(row*6323u+col*25357u);
        cell.noise=random01(cell.seed);
        cell.phase=atan2f(Y,X);
        cell.radius=d;
        // Leave space for the system clock above and account controls below.
        cell.margin=smooth(.2f,.4f,fabsf(gy/1080.f-.50f))*
                    (1.f-smooth(.1f,.31f,fabsf(gx/width-.5f)));
        if(d>1.055f && random01(cell.seed+7)<.014f) {
            float a=random01(cell.seed+1);
            cell.star=.018f+.011f*a+.25f*powf(a,16.f);
        }
        cell.rim=1.38f*gaussian((d-1.006f)/.025f)+.22f*gaussian((d-1.027f)/.056f);
        // Intersections with successive images of the same thin equatorial
        // disc. The far side forms the high arc, then a fainter inverted arc.
        Ray ray(d*critical);
        float first=atan2f(se,ey*ce);
        for(int image=0;image<3;image++) {
            float phi=first+image*pi;
            if(!ray.advance(phi)) break;
            float r=1/ray.u;
            if(r<5.80f || r>39.0f) continue;
            float az=atan2f(-ce*cosf(phi)-ey*se*sinf(phi),ex*sinf(phi));
            float pulse=smooth(5.80f,6.65f,r)*(1-smooth(22,37,r));
            float falloff=powf(7.f/r,2.23f);
            float boost=1.f-.23f*ex*sqrtf(6/r);
            float gain=image==0 ? 1.46f : (image==1 ? 1.08f : .64f);
            // Make the foreshortened front of the disc readable on the text grid.
            float front=smooth(-.25f,.82f,sinf(-az));
            gain *= 1.f+1.84f*front*(1.f-smooth(1.05f,1.90f,fabsf(X)));
            gain *= 1.f+1.90f*smooth(1.40f,3.45f,fabsf(X));
            gain *= 1.f-.52f*smooth(3.72f,5.6f,fabsf(X));
            if(image!=0 || Y<0) gain*=1.f-.28f*smooth(1.54f,2.38f,fabsf(Y));
            cell.hits[cell.count++]={r,az,pulse*falloff*boost*gain};
        }
        if(cell.count==0 && cell.rim<.001f && cell.star==0) continue;
        cells.push_back(cell);
        grid.push_back({{gx,gy,size,0.f},{0.f,0.f,0.f,0.f}});
    }
}

uint8_t Orbit::evaluate(const Cell &c,float t) const {
    float value=c.star;
    if(c.rim>.001f) value+=c.rim*(.95f+.23f*cosf(3*c.phase+4*t)+.13f*sinf(7*c.phase+5*t));
    for(int n=0;n<c.count;n++) {
        const Hit &hit=c.hits[n];
        value+=hit.weight*fibres(hit.radius,hit.angle,t);
    }
    value*=(.71f+.57f*c.noise);
    int level=int(lastTone*(1.f-expf(-1.18f*value))+.88f*c.noise);
    return uint8_t(std::clamp(level,0,lastTone));
}

void Orbit::draw(float width,float seconds,std::vector<Glyph>& grid,Atmosphere look) {
    if(canvas!=width || grid.size()!=cells.size()) trace(width,grid);
    float phase=fmodf(seconds,float(orbitSeconds));
    if(phase<0) phase+=orbitSeconds;
    int key=int(roundf(phase*orbitTicksPerSecond));
    // Keep arbitrary times exact in offscreen previews. The desktop clock
    // supplies aligned ticks, so the second pass needs no orbit sampling.
    float aligned=float(key)/orbitTicksPerSecond;
    bool cacheable=key<orbitTicks && phase==aligned;
    std::vector<uint8_t> scratch;
    auto &frame=cacheable ? frames[key] : scratch;
    if(frame.empty()) {
        float t=phase*(tau/orbitSeconds);
        frame.resize(cells.size());
        for(size_t i=0;i<cells.size();i++) frame[i]=evaluate(cells[i],t);
    }
    for(size_t i=0;i<cells.size();i++) {
        int level=frame[i];
        if(level && (look.lift>0 || look.quiet>0 || look.wake>0)) {
            const Cell &cell=cells[i];
            float accent=.21f*look.lift-.68f*cell.margin*look.quiet;
            if(look.wake>0) {
                float d=(cell.radius-(.92f+look.progress*2.8f))*2.4f;
                accent+=.38f*look.wake*std::max(0.f,1.f-d*d);
            }
            // Ordered thresholds avoid changing a whole row at once.
            level=std::clamp(int(level*(1.f+accent)+cell.noise),0,lastTone);
        }
        Tone mark=tones[level];
        grid[i].position.w=float(mark.symbol-32);
        float grey=.13f+.87f*mark.value*(.26f+.74f*mark.value);
        grid[i].ink=simd_float4{grey,grey,grey,0.f};
    }
}
