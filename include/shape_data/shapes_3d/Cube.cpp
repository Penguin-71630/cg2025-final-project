#include "Cube.hpp"
#include <chrono>
#include <random>


static std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());
static std::uniform_real_distribution<float> dist(0.0f, 1.0f);
static std::uniform_int_distribution<int> face_dist(0, 5);

inline static float randFloat(float min, float max) {
    return min + dist(rng) * (max - min);
}

std::vector<glm::vec3> Cube::getPoints(int num_points) {
    std::vector<glm::vec3> points;
    points.reserve(num_points);

    float half = m_side_length / 2.0f;

    for (int i = 0; i < num_points; i++) {
        int face = face_dist(rng);

        float u = randFloat(-half, half);
        float v = randFloat(-half, half);

        glm::vec3 point;
        switch (face) {
            case 0: point = glm::vec3(half, u, v); break;  // +X
            case 1: point = glm::vec3(-half, u, v); break; // -X
            case 2: point = glm::vec3(u, half, v); break;  // +Y
            case 3: point = glm::vec3(u, -half, v); break; // -Y
            case 4: point = glm::vec3(u, v, half); break;  // +Z
            case 5: point = glm::vec3(u, v, -half); break; // -Z
        }
        points.push_back(point + m_center);
    }

    return points;
}