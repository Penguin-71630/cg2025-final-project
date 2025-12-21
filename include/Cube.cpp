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
    int points_per_face = num_points / 6;
    int grid_resolution = std::floor(std::sqrt(points_per_face));
    
    if (grid_resolution < 2) grid_resolution = 2;

    for (int face = 0; face < 6; face++) {
        for (int row = 0; row < grid_resolution; row++) {
            for (int col = 0; col < grid_resolution; col++) {
                float u_t = (float)col / (float)(grid_resolution - 1);
                float v_t = (float)row / (float)(grid_resolution - 1);

                float u = -half + u_t * m_side_length; // Lerp(-half, half, u_t)
                float v = -half + v_t * m_side_length; // Lerp(-half, half, v_t)

                glm::vec3 p;
                switch(face) {
                    case 0: p = glm::vec3(u, v, half); break;  // Front (+Z)
                    case 1: p = glm::vec3(u, v, -half); break; // Back (-Z)
                    case 2: p = glm::vec3(half, u, v); break;  // Right (+X)
                    case 3: p = glm::vec3(-half, u, v); break; // Left (-X)
                    case 4: p = glm::vec3(u, half, v); break;  // Top (+Y)
                    case 5: p = glm::vec3(u, -half, v); break; // Bottom (-Y)
                }
                points.push_back(p + m_center);
            }
        }
    }
    
    // padding    
    int current_count = points.size();
    int needed = num_points - current_count;

    if (needed > 0 && current_count > 0) {
        for (int i = 0; i < needed; i++) {
            points.push_back(points[i % current_count]);
        }
    }

    return points;
}