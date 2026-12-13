// All distances and tangents use the physical screen metric. A row is 1.6
// column pitches. Positive yaw turns the butterfly's upward nose clockwise.
Point physical(Point v){return {v.x,v.y*aspect};}
Point logical(Point v){return {v.x,v.y/aspect};}
float len(Point a){return hypotf(a.x,a.y);}
Point unitVec(Point a){float d=std::max(.000001f,len(a));return {a.x/d,a.y/d};}
Point normal(Point a){return {-a.y,a.x};}
float dot(Point a,Point b){return a.x*b.x+a.y*b.y;}
float cross(Point a,Point b){return a.x*b.y-a.y*b.x;}
Point lerp(Point a,Point b,float t){return plus(a,delta(b,a),t);}
// Tapering clockwise spiral. The wide outer arc follows the edge of the
// painted sky, the second arc climbs between Venus and the cypress.
// The last few knots put the feet at the right-hand edge of the crown.
constexpr Point tour[]={
 home,{264,161},{235,147},{181,143},{120,128},{71,104},{54,78},
 {71,54},{112,34},{167,30},{211,20},{254,28},{304,15},{352,36},
 {397,24},{444,10},{491,16},{518,38},{504,67},{462,88},{407,93},
 {372,116},{314,121},{266,116},{231,96},{217,73},{196,57},
 {175,50},{170,33},{174,24},{168,17},perch
};
// Homeward, release the branch, coast along the lit side of the cypress,
// and dip below the bright star. The last approach is down into the window.
constexpr Point homeward[]={
 perch,{162.7f,10.7f},{167,8.8f},{178,15.8f},{187,35},{183,54},{200,70},
 {181,94},{194,119},{217,131},{252,133},{266,144},{271,154},{266,166},home
};
class Path{
    struct Step {Point p;float d,t;};
    std::vector<Step> knots;
public:
    template<size_t M> Path(const Point (&points)[M],bool returning){
        auto at=[&](int i){return points[std::clamp(i,0,int(M)-1)];};
        // Clamped cubic B-spline, with a continuous second derivative.
        float d=0;
        for(int i=-1;i<int(M);++i)for(int j=0;j<64;++j){
            float t=j/64.f,r=1-t;
            Point q{};
            q=plus(q,at(i-1),r*r*r/6);
            q=plus(q,at(i),(4-6*t*t+3*t*t*t)/6);
            q=plus(q,at(i+1),(4-6*r*r+3*r*r*r)/6);
            q=plus(q,at(i+2),t*t*t/6);
            if(!knots.empty()){
                float gap=len(physical(delta(q,knots.back().p)));
                if(gap<.025f)continue;
                d+=gap;
            }
            knots.push_back({q,d,0});
        }
        d+=len(physical(delta(points[M-1],knots.back().p)));
        knots.push_back({points[M-1],d,0});
        // Gentle S-shaped deviations along the local normal. They belong to
        // the path itself, so the head follows the actual flutter as well.
        const auto raw=knots;
        for(size_t i=1;i+1<knots.size();i++){
            Point axis=unitVec(physical(delta(raw[i+1].p,raw[i-1].p)));
            float s=raw[i].d;
            float breeze=1.92f*sinf(.084f*s+.41f*sinf(.034f*s))+.55f*sinf(.176f*s+.9f);
            knots[i].p=plus(raw[i].p,logical(normal(axis)),breeze*smooth(0,32,s)*smooth(0,48,d-s));
        }
        // Integrate travel time instead of spending equal time on each knot.
        // Slow down for the moon, tighter turns and the final approach.
        float elapsed=0;
        for(size_t i=1;i<knots.size();++i){
            auto &a=knots[i-1], &b=knots[i]; Point v=physical(delta(b.p,a.p));float gap=len(v);
            float arc=0;
            if(i+1<knots.size()){
                auto next=physical(delta(knots[i+1].p,b.p));
                arc=fabsf(atan2f(cross(v,next),dot(v,next)));
            }
            float speedCost=.96f+.095f*sinf(.041f*b.d)+.069f*sinf(.11f*b.d);
            if(!returning){
                speedCost+=.55f*expf(-sq((b.p.x-471)/47)-sq((b.p.y-34)/36));
                speedCost+=.49f*expf(-sq((b.p.x-218)/47)-sq((b.p.y-94)/23));
            }
            speedCost+=.40f*expf(-sq((d-b.d)/37));
            elapsed+=std::max(.0003f,gap*speedCost+arc*(returning?7.5f:10.5f)); b.t=elapsed;
        }
        for(auto &node:knots)node.t/=elapsed;
    }
    Point at(float u)const{
        if(u<=0)return knots.front().p;
        if(u>=1)return knots.back().p;
        auto p=std::lower_bound(knots.begin(),knots.end(),u,[](const Step&s,float t){return s.t<t;});
        auto &a=*(p-1);return lerp(a.p,p->p,(u-a.t)/(p->t-a.t));
    }
};
float rampTime(float u,float a,float b){
    u=saturate(u);
    const float sum=1-.5f*(a+b);
    if(u<a)return u*u*u*(1-u/(2*a))/(a*a*sum);
    if(u>1-b){float v=1-u;return 1-v*v*v*(1-v/(2*b))/(b*b*sum);}
    return (u-a*.5f)/sum;
}
Point pathAt(bool shortPath,float trip){
    static const Path spiral(tour,false),quick(homeward,true);
    if(shortPath)return quick.at(rampTime((1.f-trip)/.922f,.17f,.15f));
    return spiral.at(rampTime((trip-.016f)/.984f,.056f,.078f));
}
float treeWind(double sec){
    // Use the exact gust sampled by Starry::expose at the perch.
    float q=2*pi*float(std::remainder(sec-waveKeySecond,wavePeriod)/wavePeriod);
    constexpr float y=21+(perch.y+.5f)*721/rows,lag=.007f*(y-58);
    float gust=.75f*(sinf(2*q-lag)+sinf(lag)*cosf(q))+.25f*sinf(5*q)*cosf(q+lag);
    return 4.6f*smooth(206,58,y)*gust/(.625f*721/rows);
}
