#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>

enum class ShapeType {
    Shape2D,
    Shape3D,
    Text,
};


class Shape {
public:
    Shape(ShapeType p_type, const std::string p_name) : m_type(p_type), m_name(p_name) {}

    virtual ~Shape() = default;
    
    // setters and getters
    ShapeType getType() const { return m_type; }
    std::string getName() const { return m_name; }
    glm::vec3 getCenter() const { return m_center; }

    void setName(const std::string& p_name) { m_name = p_name; }
    void setCenter(glm::vec3& p_center) { m_center = p_center; }

    // pure virtual
    virtual std::vector<glm::vec3> getPoints(int num_points) = 0;

protected:
    ShapeType m_type;
    std::string m_name;
    glm::vec3 m_center = glm::vec3(0.0f);
};