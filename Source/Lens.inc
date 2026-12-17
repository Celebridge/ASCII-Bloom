// World coordinates match the disc intersections in Orbit::trace. The eye
// is at (0,-cos(elevation),sin(elevation)), looking toward the origin.
using XY=simd_float2;
using XYZ=simd_float3;
constexpr float tilt=-.10472f,elevation=.105f;
struct Images { XY near,echo; };
Images project(XYZ point,bool secondary){
    float ce=cosf(elevation),se=sinf(elevation);
    float r=simd_length(point);
    XY screen={point.x,-se*point.y-ce*point.z};
    float phi=atan2f(simd_length(screen),-ce*point.y+se*point.z);
    XY axis=simd_normalize(screen);
    float c=cosf(tilt),s=sinf(tilt);
    axis=XY{axis.x*c-axis.y*s,axis.x*s+axis.y*c};
    // Invert the disc's radial equation for this vertex's actual radius.
    auto impact=[r](float angle){
        float lo=.01f,hi=r+3;
        for(int i=0;i<20;++i){
            float b=(lo+hi)*.5f;
            Ray ray(b);
            ray.advance(angle);
            if(ray.u>1.f/r)lo=b;else hi=b;
        }
        return .5f*(lo+hi)/critical;
    };
    return {axis*impact(phi),secondary?-axis*impact(tau-phi):XY{0,0}};
}

struct FlightPose {
    float az,beat,bank;
    XYZ hub,forward,radial;
    FlightPose(lens::Visit trip,float distance){
        // Advance in disc azimuth. Do not normalize the projected velocity:
        // it naturally drops near both limbs, where motion is into the page.
        // A short cinematic slowdown on the far side keeps the lens
        // magnification from skipping across the arch between frames.
        float theta=tau*trip.turn;
        float rear=.5f-.5f*cosf(theta);
        rear*=rear;rear*=rear;rear*=rear;
        az=-pi*.5f-theta-.78f*sinf(theta)*rear;
        radial=XYZ{cosf(az),sinf(az),0};
        // A slightly raised thorax keeps the body visible end-on.
        float pitch=.23f+.045f*sinf(trip.age*4.8f);
        forward=XYZ{radial.y*cosf(pitch),-radial.x*cosf(pitch),sinf(pitch)};
        hub=radial*distance;
        float phase=trip.age*4.8f+.33f*sinf(2.7f*trip.age);
        beat=.52f+.37f*cosf(phase-.65f);
        bank=.16f+.06f*sinf(.5f*phase);
    }
    XYZ vertex(float x,float y,float size)const{
        // Tangential thorax, radial wings hinged about that same thorax.
        // Both open above the equatorial plane with a small inward bank.
        float angle=beat+(y<0?-bank:bank);
        XYZ up=simd_cross(forward,radial);
        return hub+size*(x*forward+y*cosf(angle)*radial+fabsf(y)*sinf(angle)*up);
    }
};
// At this scale a clear notch between the lobes survives a folded wing.
// x runs along the body toward the head, y across the wings.
float scaleLight(float x,float y){
    float b=fabsf(y),v=b;
    float spine=smooth(.125f,.045f,b)*smooth(.57f,.36f,fabsf(x));
    float fore=hypotf((x-.02f-.68f*v)/(.235f+.17f*v),(v-.54f)/.53f);
    float hind=hypotf((x+.12f+.55f*v)/(.16f+.22f*v),(v-.48f)/.38f);
    float wing=smooth(1.13f,.73f,std::min(fore,hind));
    return std::max(.78f*spine,wing*smooth(.055f,.22f,b));
}
