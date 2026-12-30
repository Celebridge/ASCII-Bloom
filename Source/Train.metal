// View through the window of a night train. Distances along the route use
// the same moving origin for the ballast, catenary, villages and tunnel.
constant float trainHorizon = .413f;
// Width of the view plane at unit distance, in screen-height units.
constant float trainFocal = 1.34f;
constant float trainRoute = 576.f;

struct TrainPaint {
    float3 color;
    float detail;
    char glyph;
    float mark;
};

inline uint trainHash(uint n) {
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    n *= 0x846ca68bu;
    return n ^ (n >> 16);
}

inline float trainRandom(int n, uint seed) {
    return float(trainHash(uint(n) ^ seed) >> 8) * (1.f / 16777216.f);
}

inline int trainWrap(int n, int count) {
    return (n % count + count) % count;
}

inline float trainNoise(float x, uint seed) {
    int i = int(floor(x));
    float u = fract(x);
    return mix(trainRandom(i, seed), trainRandom(i + 1, seed), u*u*(3.f - 2.f*u));
}

inline float trainRouteNoise(float position, int count, uint seed) {
    float x = position*(float(count)/trainRoute);
    int i = int(floor(x));
    float u = fract(x);
    return mix(trainRandom(trainWrap(i, count), seed),
               trainRandom(trainWrap(i + 1, count), seed), u*u*(3.f - 2.f*u));
}

inline float trainGrain(float2 p, uint seed) {
    int2 i = int2(floor(p));
    float2 u = fract(p);
    u *= u*(3.f - 2.f*u);
    uint row = uint(i.y)*0x9e3779b9u ^ seed;
    uint next = uint(i.y + 1)*0x9e3779b9u ^ seed;
    return mix(mix(trainRandom(i.x, row), trainRandom(i.x + 1, row), u.x),
               mix(trainRandom(i.x, next), trainRandom(i.x + 1, next), u.x), u.y);
}

inline float trainFill(float d, float aa) {
    return 1.f - smoothstep(-aa, aa, d);
}

inline float trainBox(float2 p, float2 extent) {
    float2 d = abs(p) - extent;
    return max(d.x, d.y);
}

inline float trainRoundedBox(float2 p, float2 extent, float radius) {
    float2 d = abs(p) - extent + radius;
    return length(max(d, 0.f)) + min(max(d.x, d.y), 0.f) - radius;
}

inline void trainLine(thread TrainPaint &p, float amount, float3 tone, char glyph) {
    p.color = mix(p.color, tone, amount);
    if (amount > .40f && amount > p.mark) {
        p.glyph = glyph;
        p.mark = amount;
    }
}

inline float trainRayAlong(float rayX, float rayZ, float lateral) {
    return lateral*rayX/rayZ;
}

inline float trainDistance(float rayZ, float lateral) {
    return lateral/rayZ;
}

inline float trainWorldBlur(float depth, float aa) {
    return depth*trainFocal*aa;
}

inline float trainBedGrain(float world, float z) {
    float v = fract(z);
    uint seed = uint(int(floor(z)));
    return mix(trainRouteNoise(world, 1344, 2003u + seed*251u),
               trainRouteNoise(world, 1344, 2003u + (seed+1u)*251u),v*v*(3.f-2.f*v));
}
// Lit compartments, seen through two layers of glass. Keep the centre of
// every pane open. Light falls across a narrow shade and a pleated curtain
// drawn against one jamb, with a soft strip reflected at the luggage rack.
inline float3 trainCompartment(float2 pane, int bay, float aa) {
    float temperature=trainRandom(bay,8943u);
    float lighting=trainRandom(bay,3211u);
    float shutter=trainRandom(bay,169u);
    float side=trainRandom(bay,449u);
    float x=pane.x*(side>.5f ? 1.f : -1.f);
    float y=pane.y;
    float3 warm=mix(float3(.936f,.622f,.332f),float3(1.f,.861f,.641f),temperature);
    float falloff=.83f+.17f*smoothstep(-.29f,.17f,y);
    float tint=.64f+.185f*lighting;
    float3 lamp=warm*(tint*falloff);
    // A fabric edge, soft horizontal blinds and a slim lit shelf.
    float pleatX=x+.024f*y;
    float fabric=(.33f+.67f*smoothstep(.23f,.88f,side))*smoothstep(.14f,.38f,pleatX);
    float fold=.65f+.23f*sin(51.f*pleatX+side*5.f)+.12f*sin(88.f*pleatX+2.f);
    lamp=mix(lamp,lamp*float3(.76f,.62f,.55f),fabric*fold);
    float closed=1.f-smoothstep(.07f,.56f,shutter);
    float rim=.285f-closed*.37f;
    float feather=.018f+.85f*aa;
    float shade=smoothstep(rim-feather,rim+feather,y);
    lamp=mix(lamp,lamp*float3(.77f,.71f,.67f),shade);
    lamp+=float3(.057f,.044f,.021f)*trainFill(abs(y-rim)-.014f,feather)*closed;
    float rack=exp2(-760.f*(y-.152f)*(y-.152f));
    lamp+=float3(.089f,.077f,.055f)*rack*(1.f-.72f*shade);
    float strip=exp2(-570.f*(y+.196f)*(y+.196f));
    lamp+=warm*strip*.065f;
    return lamp;
}

// Approximate a short shutter along the direction of motion. A rounded
// aperture spans a continuous interval on each scanline, so a single
// filtered edge suffices. The horizontal bars keep their vertical focus.
inline float trainAperture(float2 p,float2 halfSize,float radius,float aa,float travel){
    float edge=max(0.f,abs(p.y)-halfSize.y+radius);
    float width=halfSize.x-radius+sqrt(max(0.f,radius*radius-edge*edge));
    float along=trainFill(abs(p.x)-width,aa+travel);
    return along*trainFill(abs(p.y)-halfSize.y,aa+.015f);
}
inline void trainExpress(thread TrainPaint &p, float2 q, float2 pixel, float rayX,
                         float rayZ, float time) {
    const float carriageZ = 3.39f;
    const float carLength = 7.80f;
    const float speed = 14.f;
    // The flanks ride above the visible adjacent rail. Car coordinates
    // measure height from the wheel contact, not an arbitrary waterline.
    float depth = trainDistance(rayZ,1.56f);
    float height = (1.f-(q.y-trainHorizon)*trainFocal*depth)*1.59f;
    float met = trainRayAlong(rayX, rayZ, carriageZ) + speed*(time - 56.f);
    float aa = trainWorldBlur(depth, pixel.y*.93f);
    if (abs(met) > 20.f || height < -.11f || height > 2.60f) return;

    float nose = smoothstep(-19.55f, -17.50f, met);
    float tail = 1.f - smoothstep(17.20f, 19.54f, met);
    float cap = nose*tail;
    float roof = mix(1.32f, 2.292f, cap);
    float car = (met + 19.5f)/carLength;
    int section = int(floor(car));
    float gap = trainFill(abs(fract(car + .5f) - .5f) - .011f, .019f)*smoothstep(.74f,.94f,cap);
    float shape = max(abs(met + .043f) - 19.43f, max(height - roof, .16f - height));
    float body = trainFill(shape, aa);
    float bevel = smoothstep(min(roof - .37f, 1.85f), roof + .04f, height);
    float skirt = 1.f - smoothstep(.36f, .96f, height);
    float3 enamel = mix(float3(.06f,.164f,.207f),float3(.237f,.333f,.465f),bevel);
    float roofLip=trainFill(abs(height-roof+.052f)-.014f,aa);
    float edgeInk=trainFill(abs(height-roof+.007f)-.015f,aa);
    enamel+=float3(.127f,.149f,.194f)*roofLip;
    enamel=mix(enamel,float3(.042f,.062f,.105f),edgeInk);
    enamel+=float3(.038f,.061f,.079f)*smoothstep(.41f,1.62f,height);
    float band=trainFill(abs(height-1.62f)-.39f,.042f);
    enamel *= (1.f - .52f*skirt)*(1.f - .46f*gap)*(1.f-.23f*band);
    float brightRim=exp2(-250.f*(height-2.087f)*(height-2.087f));
    enamel+=float3(.056f,.068f,.084f)*brightRim*(.67f+.33f*cap);
    float flank=exp2(-4.6f*(q.x-.32f)*(q.x-.32f)-45.f*(height-.8f)*(height-.8f));
    enamel+=float3(.036f,.041f,.045f)*flank;
    float seam = trainFill(abs(height - 1.149f) - .023f, aa);
    float pinstripe = trainFill(abs(height - .97f) - .014f, aa);
    enamel += float3(.119f,.152f,.193f)*seam+float3(.327f,.233f,.144f)*pinstripe;
    float stripe=trainFill(abs(height-1.047f)-.029f,aa);
    float flange=trainFill(abs(height-.48f)-.011f,aa);
    enamel+=float3(.254f,.216f,.193f)*stripe+float3(.063f,.077f,.085f)*flange;
    float panelFade=trainFill(abs(fract(car+.5f)-.5f)-.076f,.014f);
    enamel*=1.f-.21f*panelFade;
    float doorTrim=trainFill(abs(abs(fract(car+.5f)-.5f)-.077f)-.003f,.011f);
    enamel+=float3(.049f,.084f,.102f)*doorTrim;
    float undercarriage = trainFill(max(abs(met) - 17.5f, abs(height - .15f) - .16f), aa);
    p.color = mix(p.color, float3(.019f, .021f, .035f), undercarriage*.83f);
    p.color = mix(p.color, enamel, body);
    if (body > .4f) {
        p.glyph = ' ';
        p.mark = 0.f;
    }

    float bay = fract(car)*5.f;
    float slot = fract(bay) - .5f;
    float vertical = height - 1.62f;
    // Classify the whole bay at either end, never crop a lit pane in half.
    float bayCenter = met - slot*(carLength/5.f);
    bool cabin = abs(bayCenter) < 17.35f;
    if (cabin) {
        float2 window = float2(slot*carLength/5.f, vertical);
        // Soften the edges of the fastest-moving windows by a fraction of a
        // pane. The highlights stay muted, especially beside a dim cabin.
        float exposure = speed*.007f;
        float frame = trainAperture(window,float2(.481f,.353f),.094f,aa,exposure);
        float pane = trainAperture(window,float2(.424f,.294f),.076f,aa,exposure);
        int bayIndex = int(floor(bay)) + 7*section;
        float3 warm = trainCompartment(window, bayIndex, aa);
        float bloom = exp2(-6.f*window.x*window.x - 5.9f*vertical*vertical);
        p.color += body*(1.f - frame)*warm*bloom*.18f;
        p.color = mix(p.color, float3(.048f, .048f, .065f), body*frame*.92f);
        char mark = abs(window.y-.152f)<.02f ? '-' : abs(window.x)>.345f ? '|' : ':';
        trainLine(p, body*pane, warm, mark);
    } else {
        float lampX = min(abs(met + 18.92f), abs(met - 18.77f));
        float light = exp2(-25.f*lampX*lampX - 29.f*(height - .92f)*(height - .92f));
        float3 marker = met < 0.f ? float3(.68f, .42f, .19f) : float3(.35f, .059f, .023f);
        p.color += marker*light;
    }
}

inline float trainTunnelMask(float along) {
    float first = max(198.f - along, along - 253.f);
    float second = max(453.f - along, along - 496.f);
    return trainFill(min(first, second), .58f);
}

inline TrainPaint trainTunnel(float2 q, float2 pixel, float along, float rayX, float rayZ) {
    float depth = trainDistance(rayZ, 2.03f);
    float height = 1.f - (q.y - trainHorizon)*trainFocal*depth;
    float circuit = along + trainRayAlong(rayX, rayZ, 2.03f);
    float wallU = circuit*.53f + sin(height*1.18f)*.37f;
    float wallV = height*3.5f;
    float groutRow = trainFill(abs(fract(wallV) - .5f) - .021f, .080f);
    float groutCol = trainFill(abs(fract(wallU + .5f*floor(wallV + .5f)) - .5f) - .018f, .054f);
    float stone = trainGrain(float2(wallU*1.6f, wallV*.7f), 282u);
    float3 wall = float3(.025f, .031f, .047f) + float3(.035f, .031f, .040f)*stone;
    wall *= (1.f - .23f*max(groutRow, groutCol))*(.9f + .2f*smoothstep(.25f, 1.14f, height));
    float lampDistance = (fract(circuit/7.8f + .13f) - .5f)*7.8f;
    float lamp = exp2(-1.8f*lampDistance*lampDistance - 1.72f*(height - 1.86f)*(height - 1.86f));
    float hot = exp2(-52.f*lampDistance*lampDistance - 58.f*(height - 2.01f)*(height - 2.01f));
    wall += float3(.102f, .062f, .025f)*lamp + float3(.31f, .21f, .082f)*hot;
    float cable = trainFill(abs(height - 2.22f) - .018f, trainWorldBlur(depth, pixel.y));
    wall = mix(wall, float3(.017f, .019f, .031f), cable*.72f);

    // Cabin reflections are composited in the glass plane after the
    // tunnel portal. Only the wall, cable and work lights scroll past.
    return {wall, 1.1f, ' ', 0.f};
}


struct SeatView {float3 ray,eye;float edge;};
// The opposite wall appears behind the glass at its mirror depth. The
// nearer row of empty seats has a different parallax from the window bays.
// Draw it faintly outdoors, and let dark tunnel masonry reveal the rest.
inline float3 trainGlassReflection(SeatView v,float tunnel) {
    float2 slope=v.ray.xy/v.ray.z;
    float2 far=v.eye.xy+(4.63f-v.eye.z)*slope;
    float2 near=v.eye.xy+(3.78f-v.eye.z)*slope;
    float cell=(far.x+1.04f)/2.94f;
    float bay=(fract(cell)-.5f)*2.94f;
    float glow=.75f+.25f*trainRandom(int(floor(cell)),36u);
    float3 amber=float3(.159f,.100f,.052f);
    float3 blue=float3(.080f,.106f,.159f);
    float dark=smoothstep(.02f,.89f,tunnel);
    float3 reflection=float3(0);

    float lamp=trainRoundedBox(float2(bay,far.y+1.447f),float2(.785f,.052f),.044f);
    float light=trainFill(lamp,.076f)*.65f+.32f*exp2(-4.f*max(.0f,lamp));
    float wash=exp2(-11.f*(far.y+1.477f)*(far.y+1.477f));
    float rail=exp2(-33.f*abs(far.y+1.146f));
    reflection+=amber*(.16f*wash+.87f*light+.31f*rail)*glow;
    if(tunnel>.002f){
        float pane=trainRoundedBox(float2(bay,far.y+.14f),float2(1.21f,.654f),.154f);
        float glass=exp2(-19.f*abs(pane));
        float secondary=exp2(-27.f*abs(pane+.063f));
        float wall=smoothstep(-.045f,.13f,pane)*smoothstep(-1.36f,-.79f,far.y);
        float slat=exp2(-27.f*abs(far.y-.625f));
        float3 cabin=blue*(.54f*glass+.22f*secondary+.11f*wall+.33f*slat);
        float edge=(abs(bay)-.943f)+.075f*exp2(-3.99f*far.y*far.y);
        float folds=.48f+.48f*sin((bay+edge*.47f)*27.f);
        float curtain=smoothstep(.0f,.105f,edge)*(1.f-smoothstep(.27f,.42f,edge))*
            smoothstep(-.97f,-.82f,far.y);
        cabin+=amber*curtain*(.118f+.13f*folds);
        float seat=(fract((near.x+.26f)/2.17f)-.50f)*2.17f;
        float2 wing=float2(seat,near.y-1.22f+.035f*cos(seat*3.8f));
        float back=trainRoundedBox(wing,float2(.744f,1.247f),.195f);
        float backMask=trainFill(back,.061f);
        float piping=exp2(-25.f*abs(back+.071f));
        float nap=trainGrain(near*float2(14.f,16.f),2700u);
        float linen=trainRoundedBox(wing+float2(.056f,1.078f),float2(.493f,.147f),.043f);
        float fade=1.f-smoothstep(.38f,1.61f,near.y);
        float3 fabric=blue*(.24f+.073f*nap+.45f*piping)*fade;
        fabric+=float3(.066f,.060f,.042f)*trainFill(linen,.073f);
        fabric+=amber*exp2(-20.f*abs(back))*.25f*fade;
        cabin=mix(cabin,fabric,backMask);
        reflection+=cabin*(.61f+.17f*glow);
    }
    float fresnel=.79f+.19f*smoothstep(.35f,1.62f,slope.x);
    float edge=smoothstep(.005f,.175f,-v.edge);
    return reflection*(.115f+.885f*dark)*fresnel*(.43f+.57f*edge);
}

inline NightCell trainType(TrainPaint p, float2 uv, float2 stepUV) {
    if (p.mark > .44f) {
        float emphasis = .27f + .55f*p.mark;
        return nightCell(p.glyph, p.color*(1.f - .24f*emphasis),
                         p.color + (float3(.045f, .049f, .063f) + p.color*.35f)*emphasis);
    }

    // Vary the stencil grain across cells. A patch of nearly equal tones
    // should read as a haze or surface, without forming rows of one glyph.
    constexpr char marks[] = " .`'.,::;*+xcsov&a%w#M";
    int2 address = int2(floor(uv/stepUV));
    uint field = trainHash(uint(address.x) ^ (uint(address.y)*0x9e3779b9u));
    float luminance = dot(p.color, float3(.29f, .48f, .23f));
    float index = sqrt(saturate(luminance))*20.f + (float(field & 255u)/255.f - .5f)*4.5f;
    int stencil = int(clamp(index, 0.f, float(sizeof(marks) - 2)));
    float3 contrast = min(p.color*.57f + .003f, (1.f - p.color)*.36f)*p.detail;
    float coverage = .12f + .20f*saturate(index/19.f);
    return nightCell(marks[stencil], p.color - contrast*coverage, p.color + contrast);
}

// The approved background painting is separated into registration strips
// in BakeTrain.mm. The world camera uses one eye height for both track and
// river, with the river below the raised embankment.
constant float trainSin=.5785909f;
constant float trainCos=.8156180f;
constant float trainTau=6.283185307f;
inline float4 trainTexel(texture2d<half> art,float x,float y,float lo,float hi,float mip=0.f) {
    constexpr sampler paint(coord::normalized,filter::linear,mip_filter::linear,address::clamp_to_edge);
    float guard=.5f*exp2(ceil(mip));
    float2 pos=float2(clamp(x,guard,1280.f-guard),clamp(y,lo+guard,hi-guard));
    return float4(art.sample(paint,pos/float2(1280.f,1664.f),level(mip)));
}

struct RiverView {
    float x,z,along,angle,time;
    float2 q,pixel;
};
inline float3 trainSky(texture2d<half> art,RiverView v,float2 uv,float aspect) {
    // Change the width of the view, not the angular size of the moon.
    float py=uv.y*941.f;
    float px=515.5f+(uv.x-.30831f)*941.f*aspect;
    float2 moon=float2(px-515.5f,py-121.f);
    float dist=length(moon);
    // Continue the distant silhouettes past the original field on
    // panoramic displays without introducing a second moon.
    if(px<0.f)px=392.f*(1.f-exp(px/460.f));
    if(px>1265.f)px=1265.f-532.f*(1.f-exp((1265.f-px)/591.f));
    float2 coord=float2(px,py);
    // Keep the reflected lamp confined to the far jamb on extra-wide
    // views. Continue the sky above the distant hills.
    float panoramic=smoothstep(1.80f,2.26f,aspect);
    coord.x=mix(coord.x,uv.x*1495.f+sin(uv.x*9.f)*16.f,
                panoramic*smoothstep(.39f,.75f,uv.x)*smoothstep(.0f,.19f,uv.y));
    float drift=(.8f+.2f*sin(v.angle*2.f))*sin(v.angle);
    coord.x+=drift*26.f*smoothstep(155.f,389.f,py);
    float3 sky=trainTexel(art,coord.x/1.02f,720.f+coord.y*(408.f/536.f),720,1128,.58f).rgb;
    float haze=trainGrain(float2(uv.x*8.f+sin(v.angle),uv.y*50.f+.86f*cos(v.angle)),532u);
    sky+=float3(.022f,.033f,.049f)*(haze-.5f)*smoothstep(.175f,.42f,uv.y);
    sky+=float3(.036f,.034f,.027f)*exp2(-dist*dist*.00042f)*sin(2.f*v.angle);
    return sky;
}

// Project a ray onto a vertical bank, then into the painting's reference
// camera. This is the same rigid perspective as the houses and their base.
// A large distance slows the lights on the far side of the water.
struct BankSample {float sourceX,scale,fade;};
inline BankSample trainBank(RiverView v,float origin,float depth,float direction,float size) {
    float delta=v.along+depth*v.x/v.z-origin;
    delta-=trainRoute*floor(delta/trainRoute+.50f);
    float bearing=direction*delta/depth;
    if(bearing<-.55f||bearing>1.08f)return {-1e4f,1,0};
    float den=trainCos+bearing*trainSin;
    float sx=836.f+(bearing*trainCos-trainSin)*(941.f/trainFocal)/den;
    float scale=v.z*den*size;
    return {sx,scale,smoothstep(-302.f,-237.f,sx)*(1.f-smoothstep(782.f,824.f,sx))};
}
inline float trainRipple(float2 p,float phase) {
    float d=sin(phase*13.f+p.x*1.8f-p.y*.16f);
    return .62f*trainGrain(p+float2(.63f*d,.58f*cos(phase*12.f)),1561u)
         + .38f*trainGrain(p*float2(2.51f,2.17f)-float2(.65f*cos(phase*23.f),.84f*d),873u);
}
inline float3 trainWater(RiverView v,float2 uv,thread float &wave) {
    float h=max(.002f,uv.y-.529f);
    float stretch=1.f/(.076f+h);
    float2 surface=float2((uv.x-.46f)*5.6f*stretch,39.f*log(1.f+7.f*h));
    wave=trainRipple(surface,v.angle);
    float bands=trainGrain(surface*float2(.36f,.9f)+float2(.91f*sin(v.angle*2.f),.34f),3105u);
    float movement=trainRouteNoise(v.along+surface.x*7.2f+surface.y*.72f,95,371u);
    wave=.79f*wave+.21f*movement;
    float3 color=mix(float3(.125f,.253f,.425f),float3(.062f,.151f,.259f),
                     smoothstep(.0f,.264f,h));
    color+=float3(.060f,.092f,.131f)*(wave-.5f)+float3(.041f,.082f,.122f)*(bands-.50f);
    float reflection=exp2(-55.f*(uv.x-.308f)*(uv.x-.308f));
    color+=reflection*float3(.047f,.081f,.116f)*(.28f+.72f*smoothstep(.47f,.78f,wave));
    color+=float3(.040f,.060f,.084f)*smoothstep(.70f,.88f,wave);
    return color;
}

inline float3 trainHamlet(texture2d<half> art,RiverView v,BankSample bank,
                           float3 color,float wave,float mist) {
    if(bank.fade<.0001f)return color;
    float sx=bank.sourceX+336.f;
    float2 signal=trainTexel(art,sx,1450.f,1448,1452).rg;
    float foot=490.f+168.f*signal.y;
    float size=clamp(bank.scale,.25f,1.15f);
    float shore=502.f+(foot-502.f)*size;
    float sy=foot+(v.q.y*941.f-shore)/size;
    float footprint=clamp(log2(v.pixel.y*652.f/(size*size))-.21f,.35f,3.f);
    if(sy>282.f&&sy<604.9f) {
        float4 paint=trainTexel(art,sx,1128.f+sy-285.f,1128,1448,footprint);
        float3 pigment=paint.rgb;
        pigment=mix(pigment,float3(.109f,.207f,.314f)*paint.a,mist);
        float light=smoothstep(.095f,.26f,paint.r-paint.b);
        pigment+=float3(.048f,.034f,.013f)*light*(.61f+sin(3.f*v.angle+.022f*sx));
        color=color*(1.f-bank.fade*paint.a)+bank.fade*pigment;
    }
    if(sy<499.f || sy>850.f)return color;
    float below=sy-foot;
    if(below<-.5f)return color;
    float wet=smoothstep(.5f,5.f,below)*(1.f-smoothstep(46.f,172.f,below));
    float tilt=sin(.24f*below+8.f*v.angle+.01f*sx);
    float width=4.f+.046f*below;
    float mirror=sx+width*(2.3f*(wave-.5f)+.48f*tilt);
    float reflectedY=foot-.83f*below+6.f*(wave-.5f);
    float4 grove=trainTexel(art,mirror,1128.f+reflectedY-285.f,1128,1448,2.4f);
    color=mix(color,grove.rgb*float3(.60f,.75f,.84f)+float3(.016f,.046f,.087f),
              bank.fade*grove.a*.69f*(1.f-smoothstep(.0f,99.f,below)));
    float light=.54f*trainTexel(art,mirror,1450,1448,1452).r
               +.23f*trainTexel(art,mirror+width,1450,1448,1452).r
               +.23f*trainTexel(art,mirror-width,1450,1448,1452).r;
    float glitter=.17f+.83f*smoothstep(.22f,.78f,wave+.20f*tilt);
    float warmth=wet*glitter*light*bank.fade*(1.f-.58f*mist);
    return mix(color,float3(1.f,.676f,.336f),warmth);
}

inline float3 trainLake(texture2d<half> art,RiverView v,float2 uv,float3 sky) {
    if(uv.y<.278f)return sky;
    float wave=.5f;
    float y=uv.y*941.f;
    float3 water=trainWater(v,uv,wave);
    float2 far=float2(uv.x*1672.f-798.f+v.along*(1280.f/576.f),
                      (y-504.f)*1.12f+504.f);
    float u=1280.f*fract(far.x/1280.f);
    float3 color=mix(sky,water,smoothstep(498.f,505.f,y));
    if(far.y>417.f && far.y<511.f){
        float4 distant=trainTexel(art,u,1452.f+far.y-417.f,1452,1548,.91f);
        color=color*(1.f-distant.a)+distant.rgb;
    }
    if(y>503.f&&y<560.f){
        float dx=(wave-.5f)*5.f;
        float3 light=trainTexel(art,u+dx,1452.f+74.f,1452,1548).rgb;
        float signal=smoothstep(.20f,.49f,light.r-light.b);
        color=mix(color,float3(.95f,.635f,.316f),signal*(.15f+.60f*wave)*(1.f-smoothstep(504.f,548.f,y)));
    }
    color=trainHamlet(art,v,trainBank(v,267.f,136.f,-1.f,.72f),color,wave,.28f);
    return trainHamlet(art,v,trainBank(v,0.f,109.f,1.f,1.f),color,wave,0.f);
}

// The continuous gravel bed is horizontal. The tall reeds rise above it
// on their own plane and travel much faster than the two banks.
inline void trainTrack(thread TrainPaint &p,texture2d<half> art,RiverView v) {
    float h=(v.q.y-trainHorizon)/v.z;
    if(h<.184f)return;
    float aa=v.pixel.y*.67f/v.z;
    float x=v.along+v.x/v.z*2.53f;
    // The cutouts overlap in world space. Each wrap falls in the opaque
    // centre of the other clump. A broad shutter keeps seed heads soft at
    // speed and stops individual white grains from flashing on and off.
    float field=fract(x/5.76f+.096f);
    float shift=.027f*(trainRouteNoise(x,142,728u)-.5f)+.009f*sin(6.f*v.angle+v.x/v.z*12.f);
    float y=(h-.210f-shift)/.183f;
    if(y>.0f && y<1.23f){
        float row=1548.f+clamp(y,.0f,.995f)*116.f;
        float2 u=18.f+1174.f*fract(field+float2(0,.5f));
        float weight=.5f-.5f*cos(trainTau*field);
        float4 leaves=trainTexel(art,u.x,row,1548,1664,1.66f);
        float4 next=trainTexel(art,u.y,row,1548,1664,1.66f);
        float4 tuft=mix(next,leaves,weight);
        float fill=smoothstep(.29f,.366f,h);
        float variation=trainRouteNoise(x,312,7074u);
        float3 under=mix(float3(.137f,.255f,.279f),float3(.231f,.358f,.338f),variation);
        p.color=mix(p.color,under,fill);
        p.color=p.color*(1.f-tuft.a)+tuft.rgb*(.90f+.34f*variation);
    }
    // A few pale ears stand clear of the leaf layer. Their roots are on
    // the embankment, not in the water. Integrate the plumes along travel.
    if(h>.218f && h<.38f){
        float patch=v.along+2.35f*v.x/v.z+.018f;
        int group=int(floor((patch+1.2f)/2.4f));
        int id=trainWrap(group,240);
        float seed=trainRandom(id,1803u);
        float local=patch-2.4f*group;
        if((seed>.42f || id==0) && abs(local)<1.16f){
            float stems=0,heads=0;
            for(int i=0;i<6;i++){
                float rand=trainRandom(id*6+i,689u);
                float root=-.86f+.164f*i+.107f*(rand-.5f);
                float top=.259f+.058f*rand+.017f*(seed-.55f);
                float t=saturate((.384f-h)/(.384f-top));
                float bend=.117f+.079f*rand+.014f*sin(v.angle*12.f+7.f*rand);
                float stalk=local-root-bend*t*t;
                float growth=smoothstep(top-.008f,top+.014f,h)*(1.f-smoothstep(.30f,.38f,h));
                stems=max(stems,trainFill(abs(stalk)-.016f,.080f)*growth);
                float base=local-root-bend;
                float headH=h-top+.10f*base;
                float width=saturate(1.f-abs(base-.025f)/.117f);
                heads=max(heads,trainFill(abs(headH)-.003f*width,.011f)*width);
            }
            float alpha=smoothstep(.0f,.14f,1.16f-abs(local));
            p.color=mix(p.color,float3(.231f,.356f,.333f),alpha*stems*.77f);
            p.color=mix(p.color,float3(.64f,.664f,.552f),alpha*heads*.70f);
        }
    }
    if(h<.352f)return;
    float d=1.f/(trainFocal*h);
    float world=v.along+d*v.x/v.z;
    float ballast=.38f*trainBedGrain(world,49.f*d)+.62f*trainBedGrain(world+.28f,91.f*d);
    float bed=smoothstep(.357f,.402f,h);
    float3 dirt=mix(float3(.121f,.171f,.253f),float3(.284f,.333f,.408f),ballast);
    float pitch=fract(world/.72f);
    float tie=trainFill(abs(pitch-.51f)-.179f,.176f);
    float span=trainFill(abs(h-.48f)-.069f,.017f);
    dirt=mix(dirt,float3(.105f,.133f,.195f)*(.74f+.36f*ballast),tie*span);
    dirt+=float3(.045f,.059f,.082f)*trainFill(abs(pitch-.72f)-.054f,.102f)*span;
    p.color=mix(p.color,dirt,bed);
    for(int i=0;i<2;i++){
        float dy=h-(i==0?.426f:.535f);
        float web=trainFill(abs(dy-.006f)-.008f,aa);
        p.color=mix(p.color,float3(.052f,.072f,.119f),web);
        float top=trainFill(abs(dy)-.0036f,aa);
        float shine=.70f+.25f*trainRouteNoise(world,290,1104u);
        trainLine(p,top,float3(.527f,.654f,.770f)*shine,'_');
    }
}


// A few passing poles give a scale cue. Project the shaft and brackets
// from their lateral distance, and filter them over a short shutter.
inline void trainPost(thread TrainPaint &p,RiverView v) {
    float z=3.34f;
    float x=v.along+z*v.x/v.z-32.6f;
    int pole=int(floor(x/48.f+.5f));
    float offset=(trainRandom(trainWrap(pole,12),5513u)-.5f)*6.f;
    float dx=x-48.f*float(pole)-offset;
    if(abs(dx)>.912f)return;
    float height=(trainHorizon-v.q.y)/v.z;
    float aa=.047f+min(.093f,.5f*z*v.pixel.x/(v.z*v.z));
    float width=.047f+.015f*trainRandom(trainWrap(pole,12),99u);
    float post=trainFill(abs(dx)-width,aa)*smoothstep(-.368f,-.314f,height)*trainFill(height-.477f,.008f);
    float bracket=trainFill(abs(height-.428f)-.009f,.010f)*trainFill(abs(dx-.16f)-.39f,aa);
    float brace=trainFill(abs(height-.31f-.222f*dx)-.013f,.020f)*smoothstep(-.015f,.06f,dx)*trainFill(dx-.5f,aa);
    float insulator=trainFill(trainBox(float2(dx-.372f,height-.45f),float2(.062f,.022f)),.026f);
    float3 steel=mix(float3(.035f,.062f,.114f),float3(.132f,.187f,.246f),smoothstep(.0f,.073f,dx));
    float base=trainFill(abs(height+.305f)-.041f,.011f)*trainFill(abs(dx)-.085f,aa);
    trainLine(p,max(max(post,base),.91f*max(bracket,max(brace,insulator))),steel,'|');
}

inline float3 trainRoomLight(float3 c,float2 uv,float tunnel,RiverView v) {
    float lamp=exp2(-58.f*(uv.x-.988f)*(uv.x-.988f)-26.f*(uv.y-.147f)*(uv.y-.147f));
    float cotton=smoothstep(.56f,.74f,c.r)*smoothstep(.41f,.49f,uv.y);
    float pass=smoothstep(54.10f,54.88f,v.time)*(1.f-smoothstep(56.83f,57.64f,v.time));
    float meter=fract(v.along/7.8f+.13f)-.5f;
    float glow=exp2(-22.f*meter*meter)*tunnel;
    float sky=(1.f-smoothstep(.80f,.985f,uv.x))*.42f+.23f;
    c*=1.f-float3(.27f,.44f,.59f)*tunnel*sky*(1.f-.85f*lamp);
    c+=float3(.083f,.045f,.019f)*(pass+.67f*glow)*sky*(.8f+.27f*cotton);
    return c;
}

inline NightCell night(float2 uv,float2 stepUV,constant NightFrame &f,texture2d<half> art) {
    RiverView v;
    v.angle=trainTau*(f.time/f.period);
    v.time=f.time;
    v.along=trainRoute*f.time/f.period;
    float width=f.aspect*(9.f/16.f);
    float roomScale=clamp(width,.70f,1.90f);
    float2 cabin=float2(1.f+(uv.x-1.f)*roomScale,uv.y);
    float worldX=width>=1.f ? cabin.x : .409f+(uv.x-.409f)*width;
    v.q=float2((worldX-.5f)*(16.f/9.f),uv.y);
    v.pixel=stepUV*float2(min(f.aspect,1.90f*16.f/9.f),1.f);
    float horizontal=v.q.x*trainFocal;
    v.x=trainSin+trainCos*horizontal;
    v.z=max(.205f,trainCos-trainSin*horizontal);
    // Intersect eye rays with the inner wall and the nearer upholstered
    // shoulder at different depths. Both meet the original registration at
    // zero. The moving landscape is evaluated in world space independently.
    float2 eyes=float2(.0038f*sin(5.f*v.angle)+.0013f*sin(14.f*v.angle),.0022f*sin(9.f*v.angle));
    float seat=smoothstep(.763f,.874f,cabin.x)*smoothstep(.399f,.526f,cabin.y);
    float wallZ=clamp(trainCos-(cabin.x-.5f)*(16.f/9.f)*trainFocal*trainSin,.22f,1.55f);
    float invDepth=mix(wallZ,1.38f,seat);
    float2 inside=cabin+eyes*invDepth/float2(2.39f,trainFocal);
    float4 room=trainTexel(art,inside.x*1280.f,inside.y*720.f,0,720,clamp(log2(436.f*stepUV.y),.15f,1.42f));
    float tunnel=trainTunnelMask(v.along+trainRayAlong(v.x,v.z,2.03f));
    TrainPaint p={float3(0),1.12f,' ',0.f};
    if(room.a<.9999f){
        if(tunnel<.999f){
            p.color=trainSky(art,v,uv,f.aspect);
            p.color=trainLake(art,v,uv,p.color);
            trainPost(p,v);
            trainTrack(p,art,v);
            trainExpress(p,v.q,v.pixel,v.x,v.z,v.time);
        }
        if(tunnel>.001f){
            auto interior=trainTunnel(v.q,v.pixel,v.along,v.x,v.z);
            p.color=mix(p.color,interior.color,tunnel);
            p.mark*=1.f-tunnel;
        }
        SeatView cabinView={float3(v.x,(uv.y-trainHorizon)*trainFocal,v.z),float3(eyes,0.f),-.4f};
        p.color+=trainGlassReflection(cabinView,tunnel);
        float glint=exp2(-7800.f*(cabin.x-.78f)*(cabin.x-.78f))*(.17f+.83f*smoothstep(.08f,.48f,uv.y));
        p.color+=float3(.157f,.093f,.024f)*glint;
    }
    if(room.a>.0001f){
        float3 color=trainRoomLight(room.rgb/room.a,cabin,tunnel,v);
        p.color=mix(p.color,color,room.a);
        p.mark*=1.f-room.a;
    }
    return trainType(p,uv,stepUV);
}
