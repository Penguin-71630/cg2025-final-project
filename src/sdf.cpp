#include "sdf.h"
#include <algorithm>

double sdf_circle(Vec2 p, double r) {
    return std::sqrt(p.x*p.x + p.y*p.y) - r;
}

double sdf_square(Vec2 p, double half_size) {
    double dx = std::abs(p.x) - half_size;
    double dy = std::abs(p.y) - half_size;
    return std::max(dx, dy);
}

double ease(double t) {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return 3.0*t*t - 2.0*t*t*t;
}

double lerp(double a, double b, double t) {
    return a*(1.0 - t) + b*t;
}
