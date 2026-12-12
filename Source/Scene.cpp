#include "Scene.hpp"

using namespace std;
using Color = simd_float3;

static uint32_t hash32(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU;
    x ^= x >> 15; x *= 0x846ca68bU;
    return x ^ (x >> 16);
}
static float rnd(uint32_t x) { return (hash32(x) >> 8) * (1.f/16777216); }
static float unit(float x) { return clamp(x,0.f,1.f); }
static Color mix(Color a, Color b, float s) { return a+(b-a)*unit(s); }
static float sq(float x) { return x*x; }
static float wrap(float x, float period) { return x-floorf(x/period)*period; }

// Short, inert source fragments. The streams never read user files or execute text.
static const char code[] =
    "let x=0;for(i=0;i<n;i++){v[i]=sin(t+x);}return(x>>2)&0xff;"
    "def wave(t):yield t%2;const y=Math.PI/2;f(x)=>x*x;while(*p++)"
    "01011010{}[]<>+=|?&0xFF;self.time+=dt;f32:vec3(x,y,z);if(ok)"
    "async fn main(){await tick();}0b100101;map(k=>k+1);";
static char token(uint32_t v) { return code[v%(sizeof(code)-1)]; }

void Scene::rain(float width, float t, bool green) {
    const Color jade = {0.10f,0.93f,0.50f}, ice = {0.26f,0.71f,1.f};
    // One stream per column per depth plane. Characters stay in place as
    // the highlights pass them. A long blank gap separates successive runs.
    for (int layer=0; layer<3; ++layer) {
        float size = (green? 13.2f:10.5f) * (0.78f + 0.29f*layer);
        float dy = size*1.14f, dx = size*(green?1.1f:1.65f);
        for (int i=0; i*dx<width; ++i) {
            uint32_t id = hash32(1971 + i + 12345*layer);
            if (rnd(id+1) < (green?0.08f:0.23f)+0.12f*layer) continue;
            float x = (i+0.1f+0.77f*rnd(id+2))*dx;
            float phase = rnd(id+3);
            float speed = (green ? 5.5f : 2.6f) * (0.6f+layer*0.16f+1.13f*rnd(id+5));
            int n = 9+int(rnd(id+6)*(green?39:24));
            int period = n + int((green?19:41)+rnd(id+7)*79);
            float head = t*speed + rnd(id+8)*period;
            float energy = (green ? 1.24f : 1.f) * (0.3f+0.70f*rnd(id+9)) * (0.57f+0.21f*layer);
            if (!green) energy *= 0.72f*(1-0.66f*unit(1.7f-sq((x-0.48f*width)/480.f)));
            Color ink = green ? mix(jade,Color{0.18f,1.f,0.80f},rnd(id+10)*0.65f) :
                               mix(ice,Color{0.61f,0.43f,1.f},rnd(id+10));
            int last = int(1080/dy)+1;
            for (int row=0;row<=last;++row) {
                float d = wrap(head-row,period);
                if (d>n) continue;
                uint32_t seed = id + row*371;
                float y = (row+phase)*dy;
                float tail = 1-d/n, tip = expf(-d*d*0.7f);
                float fade = unit(y/99.f)*unit((1080-y)/90.f);
                float light = (0.15f*tail+0.7f*tail*tail)*(0.5f+rnd(seed)*0.5f);
                uint32_t change = uint32_t((t+24)*(.25f+rnd(seed+2)*.9f));
                uint32_t start = id + 31*uint32_t(1000+floorf((head-row)/period));
                char c = (rnd(seed+5)<.20f || d<1.5f) ? token(hash32(seed+change)) : token(start+row);
                Color color = (ink*light + Color{0.72f,1.f,0.97f}*tip)*energy*(0.16f+0.84f*fade);
                put(x,y,size,c,color,0.55f+tip*1.5f);
            }
        }
    }
}

// An original wing pattern. Sample this small scalar field once at glyph
// centres, then discard the bitmap. Only ASCII glyphs are sent to the GPU.
void Scene::buildWing() {
    constexpr int W=520, H=780, mid=400;
    vector<uint8_t> grid(W*H);
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceGray();
    CGContextRef g = CGBitmapContextCreate(grid.data(),W,H,8,W,cs,kCGImageAlphaNone);
    CGColorSpaceRelease(cs);
    CGContextTranslateCTM(g,0,mid);
    CGContextSetLineJoin(g,kCGLineJoinRound);
    CGContextSetLineCap(g,kCGLineCapRound);
    auto M = [&](float x,float y) { CGContextBeginPath(g); CGContextMoveToPoint(g,x,y); };
    auto C = [&](float a,float b,float c,float d,float x,float y) { CGContextAddCurveToPoint(g,a,b,c,d,x,y); };
    auto finish = [&](float fill, float edge, float thick) {
        CGContextClosePath(g);
        CGContextSetGrayFillColor(g,fill,1);
        CGContextSetGrayStrokeColor(g,edge,1);
        CGContextSetLineWidth(g,thick);
        CGContextDrawPath(g,kCGPathFillStroke);
    };
    auto stroke = [&](float value,float width) {
        CGContextSetLineWidth(g,width);
        CGContextSetGrayStrokeColor(g,value,1);
        CGContextStrokePath(g);
    };
    auto spot = [&](float x,float y,float rx,float ry,float angle,float value) {
        CGContextSaveGState(g);
        CGContextTranslateCTM(g,x,y); CGContextRotateCTM(g,angle);
        CGContextSetGrayFillColor(g,value,1);
        CGContextFillEllipseInRect(g,CGRectMake(-rx,-ry,2*rx,2*ry));
        CGContextRestoreGState(g);
    };

    // Scalloped hindwing, trailing filament and radiating cells.
    M(9,-4); C(102,-46,259,-88,330,-41);
    C(355,-21,350,9,331,32); C(349,59,328,92,309,100);
    C(318,133,296,150,273,162); C(278,186,260,208,237,214);
    C(209,248,254,298,225,338); C(224,273,179,267,171,229);
    C(142,251,113,225,107,205); C(80,222,53,185,56,151);
    C(23,137,14,70,9,-4); finish(.12,.78,6);
    M(19,4); C(83,-7,226,-74,313,-29); C(310,22,126,10,19,4); finish(.50,.75,4);
    M(26,15); C(105,29,206,12,291,15); C(288,96,134,64,26,15); finish(.38,.82,5);
    M(22,24); C(132,69,179,70,256,87); C(213,160,111,96,22,24); finish(.56,.90,5);
    M(22,33); C(79,84,168,125,211,155); C(164,214,103,134,22,33); finish(.42,.77,5);
    M(24,47); C(57,95,104,139,132,180); C(110,206,63,173,24,47); finish(.59,.89,4);
    M(182,195); C(206,237,217,274,226,303); stroke(.92,6);
    const float spots[][4]={{313,0,12,18},{307,57,15,22},{277,119,15,18},{232,174,19,21},{161,209,13,12},{93,177,10,13}};
    for(auto &s:spots) {
        spot(s[0],s[1],s[2],s[3],.4,.88);
        spot(s[0]-2,s[1]-2,s[2]*.57,s[3]*.58,.4,.11);
        spot(s[0]-4,s[1]-4,4,5,.4,1);
    }

    // Swept forewing. Dark gaps outline the veins between bright scales.
    M(6,-29); C(74,-132,194,-280,450,-346); C(500,-362,507,-329,481,-287);
    C(454,-238,432,-206,426,-172); C(420,-138,414,-115,395,-104);
    C(401,-72,370,-49,350,-49); C(334,-25,315,-18,288,-20);
    C(230,1,77,22,10,9); C(9,-9,8,-22,6,-29); finish(.13,.87,6);
    M(15,-31); C(93,-155,251,-278,445,-330); C(334,-289,170,-211,15,-31); finish(.63,.94,4);
    M(29,-35); C(79,-114,214,-237,310,-248); C(356,-239,266,-171,219,-153);
    C(137,-123,78,-63,29,-35); finish(.58,.92,5);
    M(23,-25); C(128,-107,164,-129,215,-138); C(240,-125,187,-94,152,-78);
    C(113,-58,73,-32,23,-25); finish(.45,.93,5);
    M(28,-14); C(114,-41,177,-79,214,-90); C(245,-63,160,-33,120,-25);
    C(71,-14,56,-10,28,-14); finish(.64,.84,4);
    M(35,-4); C(99,-11,174,-26,222,-52); C(268,-20,124,2,35,-4); finish(.43,.88,5);
    M(237,-143); C(298,-177,343,-228,390,-237); C(394,-178,351,-151,237,-143); finish(.53,.96,5);
    M(227,-132); C(278,-134,333,-134,367,-143); C(357,-91,295,-97,227,-110); finish(.48,.83,4);
    M(227,-97); C(284,-91,311,-80,341,-86); C(338,-53,271,-58,227,-74); finish(.56,.88,4);
    M(238,-63); C(259,-59,310,-49,308,-43); C(297,-20,263,-23,238,-43); finish(.39,.78,4);
    spot(363,-261,34,11,-.51,.88); spot(412,-284,23,10,-.60,1);
    spot(451,-301,14,8,-.75,.97); spot(425,-254,11,18,.5,.71);
    spot(404,-209,8,20,.42,.98); spot(392,-164,10,14,.4,.84);
    spot(381,-119,10,11,.45,.93); spot(360,-78,8,11,.58,.86);
    M(310,-23); C(425,-65,378,-159,464,-270); stroke(.47,4);
    CGContextRelease(g);

    for(int y=-363; y<350; y+=9) for(int x=9; x<512; x+=6) {
        int v=0;
        for(int j=-3;j<=3;j++) for(int i=-2;i<=2;i++)
            v+=grid[(H-1-mid-y-j)*W+x+i];
        float val=v/(35.f*255.f);
        if(val<.035f) continue;
        uint32_t id = hash32((y+400)*W+x);
        wing.push_back({float(x),float(y),val,id});
    }
}

void Scene::butterfly(float w, float t) {
    float s = min(1.0f,w/1350.f);
    float cx = w*.476f + s*(12*sinf(t*.31f)+6*sinf(t*.53f));
    float cy = 552 + s*(10*sinf(t*.81f)+5*cosf(t*.37f));
    float roll = .038f*sinf(t*.58f)-.046f, co = cosf(roll), si = sinf(roll);
    float yaw = .11f*sinf(.64f*t);
    auto project = [&](float x, float y, float z, float size, char c, Color color, float glow) {
        float k = 2200.f/(2200.f-z);
        float u = x + yaw*z, v = y-.075f*z;
        put(cx+(u*co-v*si)*s*k,cy+(u*si+v*co)*s*k,size*s*k,c,color,glow);
    };
    // Drifting fragments around the wings, some closer to the viewer.
    static const char dust[] = ".*+.:01:.*";
    for(uint32_t i=1; i<670; ++i) {
        uint32_t id = i*10321;
        float life = wrap(t*(.014f+.042f*rnd(id))+rnd(id+1),1);
        float a = rnd(id+2)*6.283185f;
        float x = (220+560*rnd(id+3)+128*life)*cosf(a)+18*sinf(6*life+a);
        float y = (160+340*rnd(id+4))*sinf(a)-135*life+53;
        float intensity = (.08f+.65f*powf(rnd(id+5),3))*sinf(life*3.141593f);
        Color hue = mix(Color{.24f,.88f,1.f},Color{.73f,.44f,1.f},rnd(id+6));
        project(x,y,0,6+8*rnd(id+7),dust[hash32(id)%10],hue*intensity,2.2f);
    }
    // Left and right hinge about the thorax. The distal wing and lower
    // lobes trail the base, bending the projected wing in depth.
    for(int sign:{-1,1}) {
        for(auto &p:wing) {
            float u=p.x/490, v=p.y/350;
            float a = 1.53f*t - .58f*u - .47f*v + sign*.045f;
            float beat = .5f-.5f*cosf(a+.21f*sinf(2*a));
            float angle = .08f+.85f*beat*beat+.035f*sinf(a*2+v);
            float z = p.x*sinf(angle), x = p.x*cosf(angle)*sign;
            float y = p.y + 18*beat*u + 7*u*sinf(t*1.17f+v);
            float phase = rnd(p.id+1), energy = .72f+.38f*rnd(p.id+2);
            float shine = .5f+.5f*cosf(8*u-3*v-2.06f*t);
            float flicker = .9f+.1f*sinf(t*1.8f+phase*6.28f);
            float light = (.078f+1.44f*p.value)*energy*flicker*(.75f+.48f*shine);
            Color base = mix(Color{.23f,.98f,1.f},Color{.24f,.49f,1.f},.82f+v*.84f-.2f*u);
            base = mix(base,Color{.77f,.36f,1.f},v*1.28f+.05f+.17f*sinf(4*u-t*.67f));
            float edge = unit((p.value-.59f)*2.45f);
            Color ink = mix(base,Color{.91f,.98f,1.f},edge*(.60f+.33f*shine));
            uint32_t step = uint32_t((t+4)*(.18f+.38f*rnd(p.id+8))+phase);
            uint32_t idx=hash32(p.id+step);
            static const char dense[] = "%&8@90#W*A";
            static const char fine[] = "-:;.:=+~/*|";
            char c = p.value<.21f ? fine[idx%11] : (p.value>.77f ? dense[idx%10] : token(idx));
            project(x,y,z,9.3f+.85f*p.value,c,ink*light,.7f+.48f*edge);
        }
        for(int j=0; j<=17; ++j) {
            float q=j/17.f;
            float x=sign*(4+29*q+41*q*q+sinf(t+q)*q*5);
            float y=-55-137*q+51*q*q;
            project(x,y,3, j==17?15:9, j==17?'*':(j%2?'.':(sign==1?'/':char(92))),
                    Color{.47f,.85f,1.f}*(.74f+.55f*q),1.6f);
        }
    }
    for(int j=0;j<24;++j) {
        float y=-60+j*8.2f, radius=12*unit((137-y)/95)*(.80f+.2f*cosf(y*.064f));
        for(int i=-1;i<=1;i++) {
            if(i&&radius<5) continue;
            Color ink=mix(Color{.62f,.98f,1.f},Color{.64f,.42f,1.f},(y+30)/155.f);
            project(i*radius,y,10, i?9:12,i?(i==1?')':'('):"@8&%01"[j%6],
                    ink*(i?.66f:1.35f),i?.7f:1.8f);
        }
    }
}
