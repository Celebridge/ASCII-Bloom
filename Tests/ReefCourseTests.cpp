#include "Aquarium/Exhibit.hpp"
#include <cassert>
#include <compression.h>
#include <cstdio>
#include <fstream>
#include <vector>

using namespace aquarium;

static std::unique_ptr<ReefCourse> readCourse(int h){
    std::ifstream in("build/Aquariums/course-"+std::to_string(h)+".lzfse",std::ios::binary);
    assert(in.good());
    std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    auto course=std::make_unique<ReefCourse>();
    assert(compression_decode_buffer(reinterpret_cast<uint8_t*>(course.get()),sizeof(ReefCourse),
                                    bytes.data(),bytes.size(),nullptr,COMPRESSION_LZFSE)==sizeof(ReefCourse));
    assert(course->valid(h)&&!course->valid(-1)&&!course->valid(h==20?21:20));
    return course;
}
// Probe the centre line from tail stock to nose, then give the body
// a tapered envelope. The flexible fin fringe uses the pixel depth test.
struct Clearance {
    int samples=0,hits=0,inside=0,near=0;
    double gap=1.,at=0;
    void observe(const ReefSpace& space,const Fish& f,double time){
        double nearest=1.,skin=1.;
        for(double along:{-.61,-.44,-.27,-.08,.0,.156,.31}){
            const double d=along*f.L;
            const auto p=Exhibit::toScreen({f.x+d*f.ux,f.y+d*f.uy,f.z+d*f.uz});
            const double radius=along<-.49?.048:along>.23?.061:.124;
            const double distance=space.read(p.x,p.y,p.z).gap;
            nearest=min(nearest,distance);
            skin=min(skin,distance-f.L*radius*exhibitEye/(exhibitEye-p.z));
        }
        ++samples;hits+=(nearest<0);inside+=(skin<0);near+=(skin<.08);
        if(nearest<gap){gap=nearest;at=time;}
    }
    void result(int scene,int type,const char *motion)const{
        printf("Reef %d, %s, type %d: %d samples, %d close, %d axial contacts, %d envelope contacts; nearest %.5f at %.2f\n",
               scene,motion,type,samples,near,hits,inside,gap,at);
        fflush(stdout);
        assert(samples>0&&hits==0&&inside==0);
    }
};
static void swim(const ReefCourse& course,int type,bool guide){
    Passage group;
    School actors;
    AquaCue cue;
    const int count=std::min(species(type).limit,habitat(course.layout).room/species(type).cost);
    Clearance stats;
    // Sample across a full 12-minute loop even at the slower fusilier rate.
    // The pointer run deliberately crosses and taps on the fan.
    constexpr int fps=24;
    for(int frame=0;frame<(guide?84:816)*fps;frame++){
        double time=frame/double(fps);Pointer pointer;
        if(guide){
            double x=.819+.119*sin(1.3*time),y=.497+.116*cos(.86*time);
            if(course.layout==8)x=1.-x;
            pointer.set(x,y,frame%406==0?2.05:.22);
            if(frame%156==0)cue.trigger(Mode::Studio,false,time,x,y);
        }
        actors.number=0;
        group.append(actors,course.path,type,count,time,cue,pointer,&course.obstacles);
        assert(count==actors.number);
        for(int i=0;i<count;i++)stats.observe(course.obstacles,actors.shoal[i],time);
    }
    stats.result(course.layout,type,guide?"guided":"full cycle");
}
static void community(const ReefCourse& course){
    Clearance stats;
    const int h=course.layout;
    for(int type=0;type<speciesCount;type++){
        auto p=emptyPlan(h);
        if(pelagic(type)||!change(p,type,1))continue;
        const int count=std::min(species(type).limit,habitat(h).room/species(type).cost);
        for(int n=0;n<count;n++)for(int j=0;j<24*180;j++){
            double t=j/24.;
            auto pose=Exhibit::lanePose(h,type,n,t);
            auto direction=Exhibit::direction(pose.heading,pose.pitch);
            Fish f{};
            f.x=pose.p.x;f.y=pose.p.y;f.z=pose.p.z;f.L=pose.size;
            f.ux=direction.x;f.uy=direction.y;f.uz=direction.z;
            stats.observe(course.obstacles,f,t);
        }
    }
    stats.result(h,-1,"other residents");
}
int main(){
    for(int h:{20,8,21}){
        const auto course=readCourse(h);
        for(int type:{50,51}){
            swim(*course,type,false);
            swim(*course,type,true);
        }
        community(*course);
    }
}
