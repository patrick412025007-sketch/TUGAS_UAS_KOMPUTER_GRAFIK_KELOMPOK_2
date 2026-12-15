#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <fstream>

#include "camera.h"
#include "shader.h"
#include "mesh.h"
#include "obj_loader.h"
#include "texture.h"

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(0.0f, 18.0f, 34.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window);

// Helper mencari root folder secara otomatis ("" atau "../")
std::string getRootPath() {
    std::ifstream test1("shaders/basic.vert");
    if (test1.good()) return "";
    std::ifstream test2("../shaders/basic.vert");
    if (test2.good()) return "../";
    return "";
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Gagal menginisialisasi GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mini Solar System - Tahap 2 (Assets & Textures)", NULL, NULL);
    if (!window) {
        std::cerr << "Gagal membuat window GLFW" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Gagal menginisialisasi GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    std::string root = getRootPath();
    std::cout << "Root Path terdeteksi: '" << root << "'" << std::endl;

    // 1. Muat Shader
    Shader basicShader((root + "shaders/basic.vert").c_str(), (root + "shaders/basic.frag").c_str());
    Shader texturedShader((root + "shaders/textured.vert").c_str(), (root + "shaders/textured.frag").c_str());

    // 2. Muat Model .OBJ
    Mesh sphereMesh = ObjLoader::LoadOBJ(root + "assets/models/sphere.obj", true);
    Mesh stationMesh = ObjLoader::LoadOBJ(root + "assets/models/station.obj", true);

    // 3. Muat Tekstur
    unsigned int texStars   = TextureLoader::LoadTexture2D(root + "assets/textures/stars.png");
    unsigned int texSun     = TextureLoader::LoadTexture2D(root + "assets/textures/sun.png");
    unsigned int texMercury = TextureLoader::LoadTexture2D(root + "assets/textures/mercury.png");
    unsigned int texVenus   = TextureLoader::LoadTexture2D(root + "assets/textures/venus.png");
    unsigned int texEarth   = TextureLoader::LoadTexture2D(root + "assets/textures/earth.png");
    unsigned int texMars    = TextureLoader::LoadTexture2D(root + "assets/textures/mars.png");
    unsigned int texMoon    = TextureLoader::LoadTexture2D(root + "assets/textures/moon.png");
    unsigned int texStation = TextureLoader::LoadTexture2D(root + "assets/textures/station.png");

    // 4. Siapkan Cincin Orbit
    float orbitRadii[4] = { 9.0f, 13.0f, 18.0f, 23.0f };
    float planetScales[4] = { 0.75f, 1.05f, 1.25f, 0.95f };
    unsigned int planetTextures[4] = { texMercury, texVenus, texEarth, texMars };

    LineLoop orbitRings[4];
    for (int i = 0; i < 4; ++i) {
        orbitRings[i].CreateCircle(orbitRadii[i], 128);
    }

    texturedShader.use();
    glUniform1i(glGetUniformLocation(texturedShader.ID, "uTexture"), 0);

    // 5. Render Loop Utama
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        if (camera.Mode == ProjectionMode::PERSPECTIVE) {
            glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
        } else {
            glClearColor(0.05f, 0.12f, 0.22f, 1.0f);
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        std::string modeStr = (camera.Mode == ProjectionMode::PERSPECTIVE) ? "PERSPECTIVE" : "ORTHOGRAPHIC (Blueprint)";
        std::string title = "Mini Solar System [Tahap 2: Assets & Textures] | Mode (P): " + modeStr;
        glfwSetWindowTitle(window, title.c_str());

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        float aspect = (height > 0) ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;

        glm::mat4 projection = camera.GetProjectionMatrix(aspect);
        glm::mat4 view = camera.GetViewMatrix();

        // --- A. Render Objek Bertekstur ---
        texturedShader.use();
        texturedShader.setMat4("projection", projection);
        texturedShader.setMat4("view", view);
        glActiveTexture(GL_TEXTURE0);

        // 1) Latar Bintang (Sky Sphere dengan tiling 3x2)
        glDepthMask(GL_FALSE);
        glBindTexture(GL_TEXTURE_2D, texStars);
        glm::mat4 skyModel = glm::translate(glm::mat4(1.0f), camera.Position);
        skyModel = glm::scale(skyModel, glm::vec3(140.0f));
        texturedShader.setMat4("model", skyModel);
        glUniform2f(glGetUniformLocation(texturedShader.ID, "uUVScale"), 3.0f, 2.0f);
        sphereMesh.Draw();
        glDepthMask(GL_TRUE);

        // Reset UV Scale ke 1x1
        glUniform2f(glGetUniformLocation(texturedShader.ID, "uUVScale"), 1.0f, 1.0f);

        // 2) Matahari
        glBindTexture(GL_TEXTURE_2D, texSun);
        glm::mat4 sunModel = glm::scale(glm::mat4(1.0f), glm::vec3(3.6f));
        texturedShader.setMat4("model", sunModel);
        sphereMesh.Draw();

        // 3) 4 Planet
        for (int i = 0; i < 4; ++i) {
            glBindTexture(GL_TEXTURE_2D, planetTextures[i]);
            glm::mat4 planetModel = glm::translate(glm::mat4(1.0f), glm::vec3(orbitRadii[i], 0.0f, 0.0f));
            planetModel = glm::scale(planetModel, glm::vec3(planetScales[i]));
            texturedShader.setMat4("model", planetModel);
            sphereMesh.Draw();
        }

        // 4) Bulan
        glm::vec3 earthPos(orbitRadii[2], 0.0f, 0.0f);
        glBindTexture(GL_TEXTURE_2D, texMoon);
        glm::mat4 moonModel = glm::translate(glm::mat4(1.0f), earthPos + glm::vec3(2.3f, 0.2f, 0.0f));
        moonModel = glm::scale(moonModel, glm::vec3(0.35f));
        texturedShader.setMat4("model", moonModel);
        sphereMesh.Draw();

        // 5) Stasiun Luar Angkasa
        glBindTexture(GL_TEXTURE_2D, texStation);
        glm::mat4 stationModel = glm::translate(glm::mat4(1.0f), earthPos + glm::vec3(-1.8f, 0.8f, 1.1f));
        stationModel = glm::rotate(stationModel, glm::radians(25.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        stationModel = glm::scale(stationModel, glm::vec3(0.45f));
        texturedShader.setMat4("model", stationModel);
        stationMesh.Draw();

        // --- B. Render Cincin Orbit ---
        basicShader.use();
        basicShader.setMat4("projection", projection);
        basicShader.setMat4("view", view);
        basicShader.setMat4("model", glm::mat4(1.0f));
        basicShader.setVec3("uColor", glm::vec3(0.35f, 0.55f, 0.75f));

        for (int i = 0; i < 4; ++i) {
            orbitRings[i].Draw();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    sphereMesh.Destroy();
    stationMesh.Destroy();
    for (int i = 0; i < 4; ++i) {
        orbitRings[i].Destroy();
    }

    glDeleteTextures(1, &texStars);
    glDeleteTextures(1, &texSun);
    glDeleteTextures(1, &texMercury);
    glDeleteTextures(1, &texVenus);
    glDeleteTextures(1, &texEarth);
    glDeleteTextures(1, &texMars);
    glDeleteTextures(1, &texMoon);
    glDeleteTextures(1, &texStation);

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    bool isSprinting = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                        glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::FORWARD, deltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::BACKWARD, deltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::LEFT, deltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::RIGHT, deltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::UP, deltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::DOWN, deltaTime, isSprinting);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        camera.ToggleProjectionMode();
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);

}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}