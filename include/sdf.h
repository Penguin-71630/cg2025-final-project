#pragma once
#include <cmath>

struct Vec2 { double x, y; };

double sdf_circle(Vec2 p, double r);
double sdf_square(Vec2 p, double half_size);
double ease(double t);         // f(t)=3t^2-2t^3, clamp [0,1]
double lerp(double a, double b, double t);
