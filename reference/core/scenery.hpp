#pragma once
#include <cmath>
#include <ctime>

namespace lake {
enum Scene { Lake, Canyon, Seattle, Rotate, Photos, SceneCount };

// Approximate geocentric lunar elongation using the largest periodic terms
// of the lunar and solar longitude series (Meeus, Astronomical Algorithms).
inline double lunarAngle(std::time_t now){
    constexpr double rad=3.141592653589793/180;
    double days=double(now)/86400-10957.5;
    double d=(297.8502+12.19074912*days)*rad;
    double m=(357.5291+.98560028*days)*rad;
    double p=(134.9634+13.06499295*days)*rad;
    double f=(93.2721+13.22935024*days)*rad;
    double correction=6.289*sin(p)+1.274*sin(2*d-p)+.658*sin(2*d)+.214*sin(2*p)
        -2.101*sin(m)-.114*sin(2*f)+.059*sin(2*d-2*p)+.057*sin(2*d-m-p)
        +.053*sin(2*d+p)+.046*sin(2*d-m)+.041*sin(m-p)-.035*sin(d)-.02*sin(2*m);
    return std::remainder(d+correction*rad,360*rad);
}
}
