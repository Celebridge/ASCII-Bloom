// Compile alone so this checks the actual private ray solver and mesh.
#include "Orbit.cpp"
#include <cassert>
#include <cstdio>
int main(){
    float worst=0,peak=0,step=0;
    XY prev{},velocity{};
    for(int i=0;i<=864;++i){
        FlightPose pose({i/864.f,1.f,i/24.f},28);
        assert(pose.hub.z==0 && fabsf(simd_length(pose.hub)-28)<1.e-4f);
        assert(fabsf(simd_dot(pose.forward,pose.radial))<1.e-5f);
        auto images=project(pose.hub,true);
        for(XY p:{images.near,images.echo}){
            float d=simd_length(p);
            float ex=(cosf(tilt)*p.x+sinf(tilt)*p.y)/d;
            float ey=(-sinf(tilt)*p.x+cosf(tilt)*p.y)/d;
            Ray ray(d*critical);
            float angle=atan2f(sinf(elevation),ey*cosf(elevation));
            if(simd_dot(p,images.near)<0)angle+=pi;
            assert(ray.advance(angle));
            XY recovered=XY{ex*sinf(angle),-cosf(elevation)*cosf(angle)-ey*sinf(elevation)*sinf(angle)}/ray.u;
            worst=std::max(worst,simd_distance(recovered,XY{pose.hub.x,pose.hub.y}));
        }
        XY v=images.near-prev;
        if(i>1){
            float turn=fabsf(atan2f(v.x*velocity.y-v.y*velocity.x,simd_dot(v,velocity)));
            peak=std::max(peak,turn*180/pi);
        }
        if(i)step=std::max(step,139*simd_length(v));
        velocity=v;prev=images.near;
    }
    printf("Round-trip disc error %.6f at r=28, peak turn %.3f degrees, peak step %.3f\n",worst,peak,step);
    assert(peak<5 && step<10 && worst<.1f);
}
