#include "Sphere.hpp"
#include "MathConstant.hpp"

namespace MC = MathConstants;


std::vector<glm::vec3> Sphere::getPoints(int num_points) {
    std::vector<glm::vec3> points;
    points.reserve(num_points);

    for (int i = 0; i < num_points; i++) {
        float y = 1.0f - (i / (float)(num_points - 1)) * 2.0f;
        float radiusAtY = sqrt(1.0f - y * y);
        
        float golden_angle = 2.0f * MC::PI * (1.0f - 1.0f / MC::PHI); 
        float theta = golden_angle * i;

        float x = cos(theta) * radiusAtY;
        float z = sin(theta) * radiusAtY;

        points.push_back(glm::vec3(x * m_radius, y * m_radius, z * m_radius) + m_center);
    }

    return points;
}