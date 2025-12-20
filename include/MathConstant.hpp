#pragma once 

#include <cmath>


namespace MathConstants {
    inline constexpr float PI       = 3.14159265359f;
    inline constexpr float TWO_PI   = 6.28318530718f;
    inline constexpr float HALF_PI  = 1.57079632679f;
    inline constexpr float INV_PI   = 0.31830988618f; // 1/PI

    inline constexpr float PHI      = 1.61803398875f;  // golden ratio
    inline constexpr float SQRT_2   = 1.41421356237f;
    inline constexpr float DEG2RAD  = PI / 180.0f;
    inline constexpr float RAD2DEG  = 180.0f / PI;

    inline constexpr float EPSILON  = 1e-6f;
}
