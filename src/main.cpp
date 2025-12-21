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
#include "../include/Sphere.hpp"
#include "../include/Cube.hpp"
#include "imgui_internal.h"


#include <fstream>
#include <sstream>

namespace MC = MathConstants;



/* CONSTANT */
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;
const int GEN_POINTS = 50000;  // number of particles
int NUM_POINTS;

const glm::vec3 MIN_BOUND(-3.0f);
const glm::vec3 MAX_BOUND(3.0f);



/* SHADER */
const std::string FRAGMENT_PATH = "shaders/morph.frag";
const char* SHADER_NAMES[] = {
    "Linear",
    "Smooth",
    "Smoke",
    "Explode"
};
const std::vector<std::string> SHADER_PATHS = { 
    "shaders/morph_linear.vert", 
    "shaders/morph_smooth.vert",
    "shaders/morph_smoke.vert", 
    "shaders/morph_explode.vert" 
};
const int NUM_SHADERS = (int)SHADER_PATHS.size();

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
    unsigned int activeShader = glCreateProgram();
    glAttachShader(activeShader, vertexShader);
    glAttachShader(activeShader, fragmentShader);
    glLinkProgram(activeShader);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return activeShader;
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

    auto updateGPUData = [&]() {
        glBindBuffer(GL_ARRAY_BUFFER, VBO[0]);
        glBufferData(GL_ARRAY_BUFFER, pointsA.size() * sizeof(glm::vec3), pointsA.data(), GL_STATIC_DRAW);
        
        glBindBuffer(GL_ARRAY_BUFFER, VBO[1]);
        glBufferData(GL_ARRAY_BUFFER, pointsB.size() * sizeof(glm::vec3), pointsB.data(), GL_STATIC_DRAW);
    };



    // decide the points order
    auto rnd = [&]() {
        static std::random_device rd;
        static std::mt19937 rng(rd());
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

    const char* SORT_NAMES[] = {
        "Random",
        "Spatial (Axis)",
        "Morton Code"
    };
    int currentSortIndex = 0;


    // Init
    rnd();
    updateGPUData();


    // shader setup
    std::vector<unsigned int> shaderPrograms(NUM_SHADERS);
    for (int i = 0; i < NUM_SHADERS; i++) {
        shaderPrograms[i] = createShaderProgram(SHADER_PATHS[i], FRAGMENT_PATH);
    }


    // render settings
    glEnable(GL_DEPTH_TEST);
    glPointSize(3.0f);



    // Animation states
    float morphT = 0.0f;
    bool isPlaying = false;
    float animationSpeed = 0.5f;
    float lastFrame = 0.0f;
    int currentShaderIndex = 0;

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

        ImGui::Begin("Controls");
        ImGui::Text("Number of vertices: %d", NUM_POINTS);
        ImGui::Text("FPS: %.1f", io.Framerate);

        ImGui::Separator();

        // [Play Animation]
        if (ImGui::Button("Play Animation")) {
            morphT = 0.0f;
            isPlaying = true;
        }

        // [Reset]
        if (ImGui::Button("Reset")) {
            morphT = 0.0f;
            isPlaying = false;
        }

        // [[s]-->     ]
        ImGui::SliderFloat("Speed", &animationSpeed, 0.1f, 2.0f);
        ImGui::Separator();

        // [[t]-->     ]
        ImGui::Text("Progress");
        if (isPlaying) ImGui::BeginDisabled();
        ImGui::SliderFloat("t", &morphT, 0.0f, 1.0f);
        if (isPlaying) ImGui::EndDisabled();

        // [OPT] sorting policies
        ImGui::Text("Sorting Policies");
        if (ImGui::Combo("Method", &currentSortIndex, SORT_NAMES, 3)) {
            switch (currentSortIndex) {
                case 0: rnd(); break;
                case 1: sortBySpatial(); break;
                case 2: sortByMortonCode(); break;
            }
            updateGPUData();
        }

        ImGui::Separator();

        ImGui::Text("Shader");
        ImGui::Combo("Effect", &currentShaderIndex, SHADER_NAMES, NUM_SHADERS);

        ImGui::End();


        // --- Draw Scene
        unsigned int activeShader = shaderPrograms[currentShaderIndex];
        glUseProgram(activeShader);

        // Matrices
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, (float)glfwGetTime() * 0.2f, glm::vec3(0.5f, 1.0f, 0.0f));
        glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 5.0f),
                                     glm::vec3(0.0f, 0.0f, 0.0f),
                                     glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.f);

        // Update Uniforms
        unsigned int modelLoc = glGetUniformLocation(activeShader, "model");
        unsigned int viewLoc  = glGetUniformLocation(activeShader, "view");
        unsigned int projLoc  = glGetUniformLocation(activeShader, "projection");
        unsigned int tLoc     = glGetUniformLocation(activeShader, "t");
        unsigned int numPointsLoc = glGetUniformLocation(activeShader, "NUM_POINTS");
        unsigned int piLoc    = glGetUniformLocation(activeShader, "pi");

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
    for (int i = 0; i < NUM_SHADERS; i++) {
        glDeleteProgram(shaderPrograms[i]);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}

