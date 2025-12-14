#include <GLFW/glfw3.h>
#include <cstdint>
#include <vector>
#include <iostream>
#include <cmath>

#include "sdf.h"

static Vec2 map_to_plane(int x, int y, int w, int h, double span) {
    double u = (x + 0.5) / w;
    double v = (y + 0.5) / h;
    double px = (u * 2.0 - 1.0) * span;
    double py = (v * 2.0 - 1.0) * span;
    return {px, py};
}

static void framebuffer_size_callback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}

int main() {
    if (!glfwInit()) {
        std::cerr << "glfwInit failed\n";
        return 1;
    }

    // 用最保守的方式：不要求 core profile / 不用 shader / 不用 loader
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    GLFWwindow* window = glfwCreateWindow(800, 800, "SDF Morph (CPU -> GL Texture)", nullptr, nullptr);
    if (!window) {
        std::cerr << "glfwCreateWindow failed\n";
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // 影像大小（CPU 算這個解析度，再上傳）
    const int W = 512, H = 512;
    std::vector<uint8_t> pixels((size_t)W * H * 3);

    // 建一張 texture
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    glEnable(GL_TEXTURE_2D);

    // SDF 參數
    const double circle_r = 0.6;
    const double square_s = 0.6;
    const double span = 1.2;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // t 循環 0..1
        double time = glfwGetTime();
        double t = std::fmod(time, 2.0) / 2.0; // 2 秒一輪
        double f = ease(t);

        // CPU 算像素
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                Vec2 p = map_to_plane(x, y, W, H, span);
                double a = sdf_square(p, square_s);
                double b = sdf_circle(p, circle_r);
                double s = lerp(a, b, f);

                uint8_t c = (s < 0.0) ? 255 : 0;
                size_t i = (size_t)(y * W + x) * 3;
                pixels[i+0] = c;
                pixels[i+1] = c;
                pixels[i+2] = c;
            }
        }

        // 上傳 texture
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, W, H, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

        // 畫滿版 quad
        glClear(GL_COLOR_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(-1, 1, -1, 1, -1, 1);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glBegin(GL_QUADS);
            glTexCoord2f(0.f, 0.f); glVertex2f(-1.f, -1.f);
            glTexCoord2f(1.f, 0.f); glVertex2f( 1.f, -1.f);
            glTexCoord2f(1.f, 1.f); glVertex2f( 1.f,  1.f);
            glTexCoord2f(0.f, 1.f); glVertex2f(-1.f,  1.f);
        glEnd();

        glfwSwapBuffers(window);
    }

    glDeleteTextures(1, &tex);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
