#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>
#include <vector>
#include <string>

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
const int GEN_POINTS = 20000;  // number of particles
int NUM_POINTS;

const std::string VERTEX_PATH = "shaders/morph_smooth.vert";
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

/* EBO Reader (加強版) */
bool loadRubberMesh(const char* filename, 
                    std::vector<glm::vec3>& outVerts, 
                    std::vector<unsigned int>* outIndices) // 改成指標，設為 nullptr 代表不讀索引
{
    std::ifstream file(filename);
    if (!file.is_open()) {
        Msg::showFlag(Msg::FlagType::ERROR, "Failed to open file", filename);
        return false;
    }

    std::string dummy;
    int numV, numI;
    
    // 1. 讀取 Header
    file >> dummy >> numV >> dummy >> numI;
    
    // 2. 讀取頂點 (這是必須的，因為 Indices 在檔案的後半部，不能跳過不讀)
    outVerts.clear();
    // 計算中心點以便置中
    glm::vec3 center(0.0f);
    float x, y, z;
    
    for(int i=0; i<numV; i++) {
        file >> x >> y >> z;
        // 為了讓字體大一點，這裡乘上 3.0f (你可以自己調整)
        glm::vec3 p(x * 3.0f, y * 3.0f, z * 3.0f);
        outVerts.push_back(p);
        center += p;
    }

    // 自動置中校正 (把模型移到原點)
    if (numV > 0) {
        center /= (float)numV;
        for(auto& p : outVerts) {
            p -= center;
        }
    }

    // 3. 讀取索引 (只有當 outIndices 不為 null 時才存，但檔案指標必須往下走)
    if (outIndices) {
        outIndices->clear();
        unsigned int idx;
        for(int i=0; i<numI; i++) {
            file >> idx;
            outIndices->push_back(idx);
        }
        Msg::showFlag(Msg::FlagType::INFO, "Loaded Indices", std::to_string(outIndices->size()));
    }
    
    Msg::showFlag(Msg::FlagType::INFO, "Loaded Vertices", std::to_string(outVerts.size()));
    return true;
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
    std::vector<glm::vec3> pointsA, pointsB;
    std::vector<unsigned int> indices;

    if (!loadRubberMesh("src/tests/rubber_G.txt", pointsA, &indices)) {
        return -1;
    }
    if (!loadRubberMesh("src/tests/rubber_K.txt", pointsB, nullptr)) {
        return -1;
    }

    if (pointsA.size() != pointsB.size() || pointsA.empty() || indices.empty()) {
        Msg::showFlag(Msg::FlagType::ERROR, "Data mismatch or empty!");
        std::cout << "G Verts: " << pointsA.size() << std::endl;
        std::cout << "A Verts: " << pointsB.size() << std::endl;
        std::cout << "Indices: " << indices.size() << std::endl;
        return -1;
    }

    NUM_POINTS = (int)pointsA.size();

    // OpenGL buffers setup
    unsigned int VBO[2], VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(2, VBO);
    glGenBuffers(1, &EBO);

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

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);


    // shader setup
    unsigned int shaderProgram = createShaderProgram(VERTEX_PATH, FRAGMENT_PATH);
    glUseProgram(shaderProgram);

    // render settings
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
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
        glClear(GL_COLOR_BUFFER_BIT);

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
        //model = glm::rotate(model, (float)glfwGetTime() * 0.2f, glm::vec3(0.5f, 1.0f, 0.0f));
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

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1f(tLoc, morphT);
        glUniform1i(numPointsLoc, NUM_POINTS);


        // Draw Points
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);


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

