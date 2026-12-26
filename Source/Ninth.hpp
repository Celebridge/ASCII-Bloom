#pragma once
#include "Glyph.hpp"
#include "Playback.hpp"
#include <vector>
#include <algorithm>
#include <cmath>
namespace ninth {
// The landmarks are indexed in the 16:9 grid. Other layouts use the base scene.
constexpr int cols=575,rows=202;
// Each original window cell retains its upper left sample. Its other three
// samples follow the regular grid, in left-to-right subrow order.
constexpr int windowCol=264,windowRow=173,windowCols=6,windowRows=3;
constexpr int windowExtra=windowCols*windowRows*3;
constexpr double unlockAt=1.5, outbound=26.5, lockAt=34, inbound=7.5, duration=44;
constexpr double landing=unlockAt+outbound, homeAt=lockAt+inbound;
constexpr float aspect=1.6f;
struct Point {float x,y;};
constexpr Point home={266.5f,174.f}, perch={164.65f,13.55f};
struct Phase {
    float trip=1,age=0; bool returning=false;
    Point center=perch,forward={-.5f,-1.f};
    float roll=0;
    double sky=10; float skyRate=.5f,progressRate=0;
};
struct Pose { Point spot; float yaw,span,flight,light,bank,rest; };
Phase sample(double t);
Pose pose(Phase p);
// One event clock, independent of the picture's repeating phase.
class Passage {
    bool back=false,shortPath=false;
    double epoch=-1000;
    float start=1;
    struct Turn{Point p{},v{},side{};float seconds=0,join=0;};
    Turn bend{};
    float advance(double now)const;
    Point position(double now)const;
public:
    void present(Stage stage,double now);
    Phase frame(double now)const;
    void seek(Phase p,double now);
    bool locked() const {return back;}
    bool perched(double now) const {return !back && advance(now)>=1.f;}
};

// Only quiet half-speed paintings skip a draw. Orbit advances one 1/48 s
// sample per 24 Hz tick at half speed, including between butterfly visits.
// The animation uses its own absolute clock, so skipping never slows a trip.
class Cadence {
    double next=-1, fullUntil=-1;
public:
    void wake(double now){ next=-1; fullUntil=now+2.5; }
    bool due(double now,Mode mode,double speed,bool desktop,const Passage &visitor){
        if(mode==Mode::Inkwell || isPaper(mode) || !isPainting(mode) || speed!=.5 || !desktop || now<fullUntil ||
           (mode==Mode::Starry && !visitor.perched(now))){
            next=-1;
            return true;
        }
        constexpr double period=1./12, tolerance=1./96;
        if(now+tolerance<next)return false;
        // Allow normal timer jitter. Never repay a backlog after a long stall.
        if(next<0 || now>next+period*.25)next=now;
        next+=period;
        return true;
    }
};
// Map the original 575 x 202 landmarks to the current centred text grid.
// Keep the window 12 by 6 subcells so both inscriptions always fit.
struct Layout {
    int height,width,x,y;
    float ratio;
    explicit Layout(int n=rows):height(n),width(int(ceilf(1920.f/(.625f*(1080.f/n))))|1),
        x(0),y(0),ratio(float(n)/rows){
        x=column(windowCol+windowCols/2)-windowCols/2;
        y=row(windowRow+windowRows/2)-windowRows/2;
    }
    int column(float i)const{return width/2+int(roundf((i-cols/2)*ratio));}
    int row(float j)const{return int(roundf((j+.5f)*ratio-.5f));}
    size_t count()const{return size_t(height)*width;}
};
class Layer {
    std::vector<Glyph> work;
public:
    void compose(Glyph *out,const std::vector<Glyph>& field,Phase p,Layout layout=Layout());
    const std::vector<Glyph>& draw(const std::vector<Glyph>& field,Phase p);
};
}
