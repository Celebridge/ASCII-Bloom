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

#include "Lens.inc"

// Coherent spirals in disc coordinates. Integer phase multipliers let all
// bands meet at the loop boundary without snapping or reversing direction.
float fibres(float l,float az,float t,float shear,bool wide) {
    float slow=az+t, fast=az+2*t;
    float a=slow+shear*sinf(fast);
    float w=1.6f*l+.26f*sinf(2*a-3*l)+.14f*sinf(3*fast-2*l);
    float fil=18*l+.86f*sinf(a*3-5*l)+.35f*sinf(7*az+9*t+4*l);
    float strand=.5f+.5f*sinf(fil+.5f*sinf(2*a));
    float fine=.5f+.5f*sinf(39*l+1.4f*sinf(5*az+7*t-6*l)+.65f*sinf(2*a));
    float flowing=.5f+.5f*cosf(3*a-6*w);
    float glint=.5f+.5f*cosf(8*az+11*t-19*l+.4f*sinf(fil));
    float knot=std::max(0.f,cosf(2*fast+9*l));
    // Long orbiting streaks break up the near-side bands. Keep the
    // pattern locked to the disc, with slower angular drift at large radii.
    float stream=1;
    if(wide){
        float outer=smooth(.45f,1.60f,l);
        float crest=.5f+.5f*cosf(9*az+5*t-5*l+.52f*sinf(4*az+2*t+3*l));
        float current=.5f+.5f*cosf(6*az+7*t-3*l+.47f*sinf(3*az+4*t-2*l));
        stream=.63f+1.12f*((1-outer)*current*current+outer*crest*crest);
    }
    return stream*(.20f+1.75f*strand*strand*strand*strand+.47f*fine*fine*fine+.20f*glint+.31f*knot*knot)*(.64f+.63f*flowing);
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
    const float radius=shadow(width);
    const float c=cosf(tilt), s=sinf(tilt);
    const float ce=cosf(elevation), se=sinf(elevation);
    const float pitch=std::min(1.f,width*(.245f/158.f));
    dx=(1920.f/density)*pitch;
    dy=(1080.f/(density==320?108:density==575?202:density==432?152:density==864?304:252))*pitch;
    fontSize=.965f*dy;
    const float stepX=dx, stepY=dy, size=fontSize;
    int nx=int(ceilf(width/stepX-1.e-4f)), ny=int(ceilf(1080.f/stepY-1.e-4f));
    cols=nx;rows=ny;slots.assign(nx*ny,-1);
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
            if(r<5.80f || r>(wide?50.f:39.f)) continue;
            float az=atan2f(-ce*cosf(phi)-ey*se*sinf(phi),ex*sinf(phi));
            float pulse=smooth(5.80f,6.65f,r)*(1-(wide?smooth(30,50,r):smooth(22,37,r)));
            float falloff=powf(7.f/r,2.23f);
            float boost=1.f-.23f*ex*sqrtf(6/r);
            float gain=image==0 ? 1.46f : (image==1 ? 1.08f : .64f);
            // Make the foreshortened front of the disc readable on the text grid.
            float front=smooth(-.25f,.82f,sinf(-az));
            gain *= 1.f+1.84f*front*(1.f-smooth(1.05f,1.90f,fabsf(X)));
            gain *= 1.f+1.90f*smooth(1.40f,3.45f,fabsf(X));
            if(wide){
                gain*=1.f+2.55f*smooth(11,34,r);
                gain*=1.f-.62f*smooth(5.1f,7.55f,fabsf(X));
            }else gain *= 1.f-.52f*smooth(3.72f,5.6f,fabsf(X));
            if(image!=0 || Y<0) gain*=1.f-.28f*smooth(1.54f,2.38f,fabsf(Y));
            cell.hits[cell.count++]={logf(r/6.f),az,pulse*falloff*boost*gain,smooth(17,7,r)*.4f};
        }
        if(cell.count==0 && cell.rim<.001f && cell.star==0) continue;
        slots[row*nx+col]=int(cells.size());
        cells.push_back(cell);
        grid.push_back({{gx,gy,size,0.f},{0.f,0.f,0.f,0.f}});
    }
}

uint8_t Orbit::evaluate(const Cell &c,float t) const {
    float value=c.star;
    if(c.rim>.001f) value+=c.rim*(.95f+.23f*cosf(3*c.phase+4*t)+.13f*sinf(7*c.phase+5*t));
    for(int n=0;n<c.count;n++) {
        const Hit &hit=c.hits[n];
        if(hit.weight>0)value+=hit.weight*fibres(hit.logRadius,hit.angle,t,hit.shear,wide);
    }
    value*=wide?(.81f+.37f*c.noise):(.71f+.57f*c.noise);
    int level=int(lastTone*(1.f-expf(-1.18f*value))+.88f*c.noise);
    return uint8_t(std::clamp(level,0,lastTone));
}

void Orbit::draw(float width,float seconds,std::vector<Glyph>& grid,Atmosphere look) {
    if(canvas!=width || grid.size()<cells.size()) trace(width,grid);
    grid.resize(cells.size());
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
    if(look.trip.light>0)visit(grid,look.trip);
}

void Orbit::visit(std::vector<Glyph>& grid,lens::Visit flight)const{
    const float radius=shadow(canvas);
    float distance=wide?std::min(28.f,.43f*canvas*critical/radius):13.f;
    FlightPose pose(flight,distance);
    float size=std::min(193.f,canvas*.245f)*(density==320?.155f:.105f)*critical/radius;
    float far=smooth(.55f,1.f,sinf(pose.az));
    const XY origin={canvas*.5f,532};
    struct Node { XY uv; Images images; };
    // Subdivide before lensing, especially near the highly magnified rear arc.
    Node mesh[9][5];
    constexpr int steps=4;
    for(int y=0;y<=2*steps;y++)for(int x=0;x<=steps;x++){
        XY uv={2.2f*x/steps-1.1f,1.12f*(y-steps)/steps};
        auto world=pose.vertex(uv.x,uv.y,size);
        mesh[y][x]={uv,project(world,far>0)};
    }
    auto draw=[&](bool echo){
        float strength=flight.light*(echo?.82f*far:1.f);
        if(strength<.01f)return;
        auto pixel=[&](const Node &n){
            XY p=origin+radius*(echo?n.images.echo:n.images.near);
            return XY{(p.x-canvas*.5f)/dx+cols*.5f,(p.y-540)/dy+rows*.5f};
        };
        XY lo={float(cols),float(rows)},hi={0,0};
        for(int y=0;y<=2*steps;y++)for(int x=0;x<=steps;x++){
            XY point=pixel(mesh[y][x]);
            lo=simd_min(lo,point);hi=simd_max(hi,point);
        }
        int left=std::max(0,int(floorf(lo.x))),right=std::min(cols,int(ceilf(hi.x)));
        int top=std::max(0,int(floorf(lo.y))),bottom=std::min(rows,int(ceilf(hi.y)));
        if(left>=right || top>=bottom)return;
        // Union overlapping wing samples before quantizing to one ASCII mark.
        std::vector<std::array<float,9>> mask((right-left)*(bottom-top));
        auto triangle=[&](const Node &a,const Node &b,const Node &c){
            XY p=pixel(a),q=pixel(b),r=pixel(c);
            auto cross=[](XY a,XY b){return a.x*b.y-a.y*b.x;};
            float det=cross(q-p,r-p);
            if(fabsf(det)<1.e-6f)return;
            XY mn=simd_min(p,simd_min(q,r)),mx=simd_max(p,simd_max(q,r));
            for(int j=std::max(top,int(floorf(mn.y)));j<std::min(bottom,int(ceilf(mx.y)));j++)
            for(int i=std::max(left,int(floorf(mn.x)));i<std::min(right,int(ceilf(mx.x)));i++){
                auto &samples=mask[(j-top)*(right-left)+i-left];
                for(int n=0;n<9;n++){
                    XY v=XY{i+(n%3+.5f)/3,j+(n/3+.5f)/3}-p;
                    float u=cross(v,r-p)/det,w=cross(q-p,v)/det;
                    if(u<0 || w<0 || u+w>1)continue;
                    XY uv=a.uv+(b.uv-a.uv)*u+(c.uv-a.uv)*w;
                    samples[n]=std::max(samples[n],scaleLight(uv.x,uv.y));
                }
            }
        };
        for(int j=0;j<2*steps;j++)for(int i=0;i<steps;i++){
            triangle(mesh[j][i],mesh[j+1][i],mesh[j][i+1]);
            triangle(mesh[j+1][i+1],mesh[j][i+1],mesh[j+1][i]);
        }
        for(int j=top;j<bottom;j++)for(int i=left;i<right;i++){
            float coverage=0;
            for(float v:mask[(j-top)*(right-left)+i-left])coverage+=v/9.f;
            int idx=slots[j*cols+i];
            XY pos={canvas*.5f+(i+.5f-cols*.5f)*dx,540+(j+.5f-rows*.5f)*dy};
            // Only the silhouette changes. Leave gaps and surrounding
            // filaments untouched, including on the bright near side.
            float lift=.89f*strength*smooth(.014f,.79f,coverage);
            if(lift<=0)continue;
            int base=0;
            if(idx>=0){
                int symbol=int(grid[idx].position.w)+32;
                while(base<lastTone && tones[base].symbol!=symbol)++base;
            }
            float level=base+(lastTone-base)*lift;
            int k=std::clamp(int(level+.5f),0,lastTone);
#ifdef BLOOM_ORBIT_STUDY
            extern bool highlightFlight;
            if(k==base && !highlightFlight)continue;
#else
            if(k==base)continue;
#endif
            auto mark=tones[k];
            float grey=.13f+.87f*mark.value*(.26f+.74f*mark.value);
            Glyph g={{pos.x,pos.y,fontSize,float(mark.symbol-32)},{grey,grey,grey,0}};
#ifdef BLOOM_ORBIT_STUDY
            if(highlightFlight){
                float tint=smooth(.04f,.32f,lift);
                g.ink+=tint*(simd_float4{1.f,.50f,.12f,0}-g.ink);
            }
#endif
            if(idx>=0){
                grid[idx].position.w=g.position.w;
                grid[idx].ink=g.ink;
            }
            else grid.push_back(g);
        }
    };
    draw(false);
    draw(true);
    // The words occupy the disc itself and dissolve one glyph at a time.
    constexpr char line[]="Even light must bend to see you twice.";
    float reveal=flight.light*smooth(.30f,.43f,sinf(pose.az));
    if(reveal>0 && cols>=240){
        int row=rows/2-4, col=cols/2+int(radius*1.77f/dx);
        for(int n=0;line[n] && col+n<cols;n++){
            int i=slots[row*cols+col+n];
            if(i<0 || cells[i].noise>=reveal)continue;
            auto &g=grid[i];
            g.position.w=float(line[n]-32);
            float grey=.52f;
            for(auto m:tones)if(line[n]==m.symbol)grey=.13f+.87f*m.value*(.26f+.74f*m.value);
            g.ink={grey,grey,grey,0};
        }
    }
}
