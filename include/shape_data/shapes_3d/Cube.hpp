#pragma once
#include "../Shape.hpp"

class Cube : public Shape {
public:
    Cube(const std::string& name,
         float side_length = 1.0f,
         glm::vec3 center = glm::vec3(0.0f)) : Shape(ShapeType::Shape3D, name), m_side_length(side_length), m_center(center) {}

    virtual std::vector<glm::vec3> getPoints(int num_points) override;
    
private:
    float m_side_length;
    glm::vec3 m_center;
};
