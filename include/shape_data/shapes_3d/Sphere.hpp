#pragma once
#include "../Shape.hpp"

class Sphere : public Shape {
public:
    Sphere(const std::string& name,
           float radius = 1.0f,
           glm::vec3 center = glm::vec3(0.0f)) : Shape(ShapeType::Shape3D, name), m_radius(radius), m_center(center) {}

    virtual std::vector<glm::vec3> getPoints(int num_points) override;

private:
    float m_radius;
    glm::vec3 m_center;
};