#pragma once
#include <algorithm>
#include <cmath>
#include <limits>

namespace harbour {
struct Morning {
    float reveal=0;
    float wing=0;
    float mist=0;
};
// The solar clock never sees playback speed, the loop counter, or the
// monotonic lock-screen clock. Equations follow NOAA's solar calculator.
// Longitude is positive east. Times are UTC seconds since the Unix epoch.
struct Site {double latitude, longitude;};
constexpr double visitSeconds=600., transition=15.;
inline double sunrise(Site site,double stamp){
    constexpr double rad=3.141592653589793/180.;
    constexpr double missing=std::numeric_limits<double>::quiet_NaN();
    if(!std::isfinite(stamp) || !(std::abs(site.latitude)<90) || !(std::abs(site.longitude)<=180))return missing;
    // Choose the day by local mean solar time. East of 105 degrees, the
    // rising limb can cross the horizon before midnight in UTC.
    double day=std::floor(stamp/86400.+site.longitude/360.);
    double minute=360.-4*site.longitude;
    for(int n=0;n<3;n++){
        double t=(day-10957.5+minute/1440.)/36525.;
        double L=rad*std::fmod(280.46646+t*(36000.76983+.0003032*t),360.);
        double M=rad*(357.52911+t*(35999.05029-.0001537*t));
        double e=.016708634-t*(.000042037+.0000001267*t);
        double C=rad*((1.914602-t*(.004817+.000014*t))*std::sin(M)
            +(.019993-.000101*t)*std::sin(2*M)+.000289*std::sin(3*M));
        double omega=rad*(125.04-1934.136*t);
        double lambda=L+C-rad*(.00569+.00478*std::sin(omega));
        double eps=rad*(23.+(26.+(21.448-t*(46.815+t*(.00059-.001813*t)))/60.)/60.+.00256*std::cos(omega));
        double dec=std::asin(std::sin(eps)*std::sin(lambda));
        double y=std::tan(.5*eps); y*=y;
        double eq=4/rad*(y*std::sin(2*L)-2*e*std::sin(M)+4*e*y*std::sin(M)*std::cos(2*L)
                         -.5*y*y*std::sin(4*L)-1.25*e*e*std::sin(2*M));
        double phi=site.latitude*rad;
        double cosH=(std::cos(90.833*rad)-std::sin(phi)*std::sin(dec))/(std::cos(phi)*std::cos(dec));
        if(std::abs(cosH)>1)return missing;
        minute=720.-4*(site.longitude+std::acos(cosH)/rad)-eq;
    }
    return day*86400.+minute*60.;
}
inline Morning visit(double elapsed,double duration=visitSeconds,double fade=transition){
    if(!(elapsed>0 && elapsed<duration))return {};
    double t=std::clamp(std::min(elapsed,duration-elapsed)/fade,0.,1.);
    double open=.5-.5*std::cos(6.28318530718*elapsed/5.4+.17*std::sin(elapsed*.84));
    return {float(t*t*(3-2*t)),float(open),0};
}
inline Morning rehearsal(double seconds){
    // Only compress the wait and dissolve. Keep the natural wing beat.
    return visit(seconds-1.,14.,2.5);
}
}
