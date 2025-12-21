#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>
#include <random>
#include <vector>
#include <string>
#include <chrono>
#include <random>

#include "../include/flagMessage.hpp"
#include "../include/MathConstant.hpp"
#include "../include/shape_data/shapes_3d/Sphere.hpp"
#include "../include/shape_data/shapes_3d/Cube.hpp"


#include <fstream>
#include <sstream>

namespace MC = MathConstants;



/* CONSTANT */
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;
const int GEN_POINTS = 5000;  // number of particles
int NUM_POINTS;

const glm::vec3 MIN_BOUND(-3.0f);
const glm::vec3 MAX_BOUND(3.0f);

const std::string VERTEX_PATH = "shaders/morph_explode.vert";
const std::string FRAGMENT_PATH = "shaders/morph.frag";


/* SHADER */
std::string loadShaderSource(const std::string filename) {
    std::ifstream file(filename);
    std::stringstream buf;
    std::string ret = "";
    if (file.is_open()) {
        buf << file.rdbuf();
        ret = buf.str();
        file.close();
    } else {
        Msg::showFlag(Msg::FlagType::ERROR, "Couldn't open shader file", filename);
    }
    return ret;
}

unsigned int createShaderProgram(const std::string vertexPath, const std::string fragmentPath) {
    // vertex shader
    std::string _vertexShaderSource = loadShaderSource(vertexPath);
    const char*  vertexShaderSource = _vertexShaderSource.c_str();

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // fragment shader
    std::string _fragmentShaderSource = loadShaderSource(fragmentPath);
    const char*  fragmentShaderSource = _fragmentShaderSource.c_str();
    
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    // Link
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return shaderProgram;
}

/* CALLBACK */
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

/* POINTS LOADER */
void loadPoints(std::vector<glm::vec3>& points, const std::string filename) {
    std::ifstream file(filename);
    float x, y, z;
    points.clear();
    while (file >> x >> y >> z) {
        points.push_back(glm::vec3(x, y, z));
    }
}

struct Triangle {
    glm::vec3 p1, p2, p3;
    float centerY;
};

std::vector<Triangle> toTriangles(const std::vector<glm::vec3>& raw) {
    std::vector<Triangle> tris;
    for (size_t i = 0; i < raw.size(); i += 3) {
        Triangle t;
        t.p1 = raw[i];
        t.p2 = raw[i+1];
        t.p3 = raw[i+2];
        t.centerY = (t.p1.y + t.p2.y + t.p3.y) / 3.0f; // 算重心
        tris.push_back(t);
    }
    return tris;
}

std::vector<glm::vec3> toVec3(const std::vector<Triangle>& tris) {
    std::vector<glm::vec3> raw;
    for (const auto& t : tris) {
        raw.push_back(t.p1);
        raw.push_back(t.p2);
        raw.push_back(t.p3);
    }
    return raw;
}


/* MORTON CODE */
// Source: https://zhuanlan.zhihu.com/p/468542418
uint32_t expand_bits(uint32_t v) {
    v = (v * 0x00010001u) & 0xFF0000FFu;
    v = (v * 0x00000101u) & 0x0F00F00Fu;
    v = (v * 0x00000011u) & 0xC30C30C3u;
    v = (v * 0x00000005u) & 0x49249249u;
    return v;
}

uint32_t getMorton3D(float x, float y, float z) {
    // map [min, max] to [0, 1023]
    uint32_t ux = (uint32_t)(glm::clamp((x - MIN_BOUND.x) / (MAX_BOUND.x - MIN_BOUND.x), 0.0f, 1.0f) * 1023.0f);
    uint32_t uy = (uint32_t)(glm::clamp((y - MIN_BOUND.y) / (MAX_BOUND.y - MIN_BOUND.y), 0.0f, 1.0f) * 1023.0f);
    uint32_t uz = (uint32_t)(glm::clamp((z - MIN_BOUND.z) / (MAX_BOUND.z - MIN_BOUND.z), 0.0f, 1.0f) * 1023.0f);

    uint32_t xx = expand_bits(ux);
    uint32_t yy = expand_bits(uy);
    uint32_t zz = expand_bits(uz);
    return xx | (yy << 1) | (zz << 2);
}


int main() {
    /* GLFW */
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
     
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "3D Morphing", NULL, NULL);
    if (window == NULL) {
        Msg::showFlag(Msg::FlagType::ERROR, "Failed to create GLFW window");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);


    /* GLAD */
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        Msg::showFlag(Msg::FlagType::ERROR, "Failed to initialize GLAD");
        return -1;
    }

    
    /* ImGui */
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    /* =================================================================== */

    // data generation
    Sphere sphere("MySphere", 1.0f, glm::vec3(-0.5f, -0.5f, -0.5f));
    Cube cube("Mycube", 1.5f, glm::vec3(0.5f, 0.5f, 0.5f));

    std::vector<glm::vec3> pointsA = sphere.getPoints(GEN_POINTS);
    std::vector<glm::vec3> pointsB = cube.getPoints(GEN_POINTS);

    NUM_POINTS = (int)pointsA.size();

    // decide the points order
    auto rnd = [&]() {
        static std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());
        std::shuffle(pointsA.begin(), pointsA.end(), rng);
        std::shuffle(pointsB.begin(), pointsB.end(), rng);
    };

    auto sortBySpatial = [&]() {
        auto sortRule = [&](const glm::vec3& a, const glm::vec3& b) {
            return (abs(a.x - b.x) > MC::EPSILON ? a.x < b.x : 
                        abs(a.y - b.y) > MC::EPSILON ? a.y < b.y : a.z < b.z);
        };
        std::sort(pointsA.begin(), pointsA.end(), sortRule);
        std::sort(pointsB.begin(), pointsB.end(), sortRule);
    };

    auto sortByMortonCode = [&]() {
        auto sortRule = [&](const glm::vec3& a, const glm::vec3& b) {
            return getMorton3D(a.x, a.y, a.z) < getMorton3D(b.x, b.y, b.z);
        };
        std::sort(pointsA.begin(), pointsA.end(), sortRule);
        std::sort(pointsB.begin(), pointsB.end(), sortRule);
    };


    //rnd();
    sortBySpatial();
    //sortByMortonCode();


    /*
    std::vector<glm::vec3> pointsA;
    std::vector<glm::vec3> pointsB;

    loadPoints(pointsA, "src/tests/mesh_A.txt");
    loadPoints(pointsB, "src/tests/mesh_G.txt");

    NUM_POINTS = (int)pointsA.size();

    std::vector<Triangle> trisA = toTriangles(pointsA);
    std::vector<Triangle> trisB = toTriangles(pointsB);

    auto triSort = [](const Triangle& a, const Triangle& b) {
        if (abs(a.centerY - b.centerY) < MC::EPSILON) return a.p1.x < b.p1.x;
        return a.centerY < b.centerY;
    };

    std::sort(trisA.begin(), trisA.end(), triSort);
    std::sort(trisB.begin(), trisB.end(), triSort);

    pointsA = toVec3(trisA);
    pointsB = toVec3(trisB);
    */


    // OpenGL buffers setup
    unsigned int VBO[2], VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(2, VBO);

    glBindVertexArray(VAO);

    // VBO[0]: Shape A (Sphere) -> Attribute 0
    glBindBuffer(GL_ARRAY_BUFFER, VBO[0]);
    glBufferData(GL_ARRAY_BUFFER, pointsA.size() * sizeof(glm::vec3), pointsA.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);

    // VBO[1]: Shape B (Cube) -> Attribute 1
    glBindBuffer(GL_ARRAY_BUFFER, VBO[1]);
    glBufferData(GL_ARRAY_BUFFER, pointsB.size() * sizeof(glm::vec3), pointsB.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(1);


    // shader setup
    unsigned int shaderProgram = createShaderProgram(VERTEX_PATH, FRAGMENT_PATH);
    glUseProgram(shaderProgram);

    // render settings
    glEnable(GL_DEPTH_TEST);
    glPointSize(3.0f);



    // Animation states
    float morphT = 0.0f;
    bool isPlaying = false;
    float animationSpeed = 0.5f;

    float lastFrame = 0.0f;

    while (!(glfwWindowShouldClose(window))) {
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        glfwPollEvents();

        // animation
        if (isPlaying) {
            morphT += animationSpeed * deltaTime;
            if (morphT >= 1.0f) {
                morphT = 1.0f;
                isPlaying = false;
            }
        }

        // background
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // --- ImGui render start ---
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Morphing Controls");
        ImGui::Text("Number of vertices: %d", NUM_POINTS);
        ImGui::Text("FPS: %.1f", io.Framerate);
        ImGui::Separator();

        // [Play Button Logic]
        if (ImGui::Button("Play Animation")) {
            morphT = 0.0f;
            isPlaying = true;
        }

        ImGui::SliderFloat("Speed", &animationSpeed, 0.1f, 2.0f);
        ImGui::Separator();

        // [Slider Logic]
        ImGui::Text("Morph Progress");
        if (isPlaying) {
            ImGui::BeginDisabled();
        }
        ImGui::SliderFloat("t", &morphT, 0.0f, 1.0f);
        if (isPlaying) {
            ImGui::EndDisabled();
        }

        ImGui::End();


        // --- Draw Scene
        glUseProgram(shaderProgram);

        // Matrices
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, (float)glfwGetTime() * 0.2f, glm::vec3(0.5f, 1.0f, 0.0f));
        glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 5.0f),
                                     glm::vec3(0.0f, 0.0f, 0.0f),
                                     glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.f);

        // Update Uniforms
        unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
        unsigned int viewLoc  = glGetUniformLocation(shaderProgram, "view");
        unsigned int projLoc  = glGetUniformLocation(shaderProgram, "projection");
        unsigned int tLoc     = glGetUniformLocation(shaderProgram, "t");
        unsigned int numPointsLoc = glGetUniformLocation(shaderProgram, "NUM_POINTS");
        unsigned int piLoc    = glGetUniformLocation(shaderProgram, "pi");

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1f(tLoc, morphT);
        glUniform1i(numPointsLoc, NUM_POINTS);
        glUniform1f(piLoc, MC::PI);

        // Draw Points
        glBindVertexArray(VAO);
        glDrawArrays(GL_POINTS, 0, NUM_POINTS);

        // --- ImGui Render End ---
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }


    /* =================================================================== */

    /* clean up */
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(2, VBO);
    glDeleteProgram(shaderProgram);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}

