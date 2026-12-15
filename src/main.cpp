#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cstdio>

#include "camera.h"
#include "shader.h"
#include "mesh.h"
#include "obj_loader.h"
#include "texture.h"
#include "frame_timer.h"
#include "solar_system.h"

// Ukuran Window
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Kamera & Input State
Camera camera(glm::vec3(0.0f, 18.0f, 34.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Status Simulasi & Kontrol
FrameTimer timer;
bool sunLightEnabled = true;
bool vsyncEnabled = true;

// Deklarasi Callback
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window);

// Deteksi otomatis direktori root proyek
std::string getRootPath() {
    std::ifstream test1("shaders/phong.vert");
    if (test1.good()) return "";
    std::ifstream test2("../shaders/phong.vert");
    if (test2.good()) return "../";
    return "";
}

int main() {
    // 1. Inisialisasi GLFW
    if (!glfwInit()) {
        std::cerr << "Gagal menginisialisasi GLFW" << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mini Solar System - Kelompok 2", NULL, NULL);
    if (!window) {
        std::cerr << "Gagal membuat window GLFW" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(vsyncEnabled ? 1 : 0);

    // Registrasi Callback
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // 2. Inisialisasi GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Gagal menginisialisasi GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    std::string root = getRootPath();

    // 3. Muat Shader
    Shader phongShader((root + "shaders/phong.vert").c_str(), (root + "shaders/phong.frag").c_str());
    Shader unlitShader((root + "shaders/phong.vert").c_str(), (root + "shaders/unlit.frag").c_str());
    Shader lineShader((root + "shaders/basic.vert").c_str(), (root + "shaders/basic.frag").c_str());

    // 4. Muat Model .OBJ
    Mesh sphereMesh = ObjLoader::LoadOBJ(root + "assets/models/sphere.obj", true);
    Mesh stationMesh = ObjLoader::LoadOBJ(root + "assets/models/station.obj", true);

    // 5. Muat Tekstur
    unsigned int texStars   = TextureLoader::LoadTexture2D(root + "assets/textures/stars.png");
    unsigned int texSun     = TextureLoader::LoadTexture2D(root + "assets/textures/sun.png");
    unsigned int texMercury = TextureLoader::LoadTexture2D(root + "assets/textures/mercury.png");
    unsigned int texVenus   = TextureLoader::LoadTexture2D(root + "assets/textures/venus.png");
    unsigned int texEarth   = TextureLoader::LoadTexture2D(root + "assets/textures/earth.png");
    unsigned int texMars    = TextureLoader::LoadTexture2D(root + "assets/textures/mars.png");
    unsigned int texMoon    = TextureLoader::LoadTexture2D(root + "assets/textures/moon.png");
    unsigned int texStation = TextureLoader::LoadTexture2D(root + "assets/textures/station.png");

    unsigned int planetTextures[4] = { texMercury, texVenus, texEarth, texMars };
    float planetSpecular[4] = { 0.15f, 0.25f, 0.75f, 0.20f }; // Lautan Bumi lebih mengilap
    float planetShininess[4] = { 16.0f, 24.0f, 48.0f, 16.0f };

    // 6. Siapkan Simulasi Tata Surya & Cincin Orbit
    SolarSystem solarSystem;
    LineLoop orbitRings[4];
    for (int i = 0; i < 4; ++i) {
        orbitRings[i].CreateCircle(solarSystem.planets[i].orbitRadius, 128);
    }

    phongShader.use();
    glUniform1i(glGetUniformLocation(phongShader.ID, "uTexture"), 0);

    unlitShader.use();
    glUniform1i(glGetUniformLocation(unlitShader.ID, "uTexture"), 0);

    // 7. Render Loop Utama
    while (!glfwWindowShouldClose(window)) {
        timer.Update();
        processInput(window);

        // Update animasi orbit & rotasi tata surya
        solarSystem.Update(timer.simDeltaTime);

        // Update Title Bar (FPS, Status Mode, Cahaya, V-Sync, Kecepatan Waktu)
        char titleBuf[256];
        std::snprintf(
            titleBuf, sizeof(titleBuf),
            "Mini Solar System | FPS: %d | VSync(V): %s | Light(L): %s | Proj(P): %s | Speed([/]): %.2fx%s",
            timer.fps,
            vsyncEnabled ? "ON" : "OFF",
            sunLightEnabled ? "ON" : "OFF",
            (camera.Mode == ProjectionMode::PERSPECTIVE) ? "Perspective" : "Ortho",
            timer.timeScale,
            timer.paused ? " [PAUSED]" : ""
        );
        glfwSetWindowTitle(window, titleBuf);

        // Bersihkan Buffer Warna & Depth
        if (camera.Mode == ProjectionMode::PERSPECTIVE) {
            glClearColor(0.02f, 0.02f, 0.04f, 1.0f);
        } else {
            glClearColor(0.04f, 0.11f, 0.20f, 1.0f);
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        float aspect = (height > 0) ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;

        glm::mat4 projection = camera.GetProjectionMatrix(aspect);
        glm::mat4 view = camera.GetViewMatrix();

        glActiveTexture(GL_TEXTURE0);

        // --- A. Render Latar Bintang & Matahari (Unlit / Emissive) ---
        unlitShader.use();
        unlitShader.setMat4("projection", projection);
        unlitShader.setMat4("view", view);

        // 1) Sky Sphere (Tiling 3x2)
        glDepthMask(GL_FALSE);
        glBindTexture(GL_TEXTURE_2D, texStars);
        glm::mat4 skyModel = glm::translate(glm::mat4(1.0f), camera.Position);
        skyModel = glm::scale(skyModel, glm::vec3(150.0f));
        unlitShader.setMat4("model", skyModel);
        glUniform2f(glGetUniformLocation(unlitShader.ID, "uUVScale"), 3.0f, 2.0f);
        unlitShader.setVec3("uTint", glm::vec3(1.0f, 1.0f, 1.0f));
        sphereMesh.Draw();
        glDepthMask(GL_TRUE);

        // Reset UV Scale ke 1x1
        glUniform2f(glGetUniformLocation(unlitShader.ID, "uUVScale"), 1.0f, 1.0f);

        // 2) Matahari di Pusat (0,0,0)
        glBindTexture(GL_TEXTURE_2D, texSun);
        unlitShader.setMat4("model", solarSystem.GetSunModelMatrix());
        unlitShader.setVec3("uTint", sunLightEnabled ? glm::vec3(1.15f, 1.10f, 0.95f) : glm::vec3(0.35f, 0.30f, 0.25f));
        sphereMesh.Draw();

        // --- B. Render Planet, Bulan, & Stasiun Luar Angkasa (Phong Lighting) ---
        phongShader.use();
        phongShader.setMat4("projection", projection);
        phongShader.setMat4("view", view);
        glUniform2f(glGetUniformLocation(phongShader.ID, "uUVScale"), 1.0f, 1.0f);

        phongShader.setVec3("uLightPos", glm::vec3(0.0f, 0.0f, 0.0f));
        phongShader.setVec3("uLightColor", glm::vec3(1.0f, 0.96f, 0.88f));
        phongShader.setVec3("uViewPos", camera.Position);
        glUniform1i(glGetUniformLocation(phongShader.ID, "uLightEnabled"), sunLightEnabled ? 1 : 0);

        // 3) 4 Planet Utama
        for (int i = 0; i < 4; ++i) {
            glBindTexture(GL_TEXTURE_2D, planetTextures[i]);
            phongShader.setMat4("model", solarSystem.planets[i].modelMatrix);
            glUniform1f(glGetUniformLocation(phongShader.ID, "uSpecularStrength"), planetSpecular[i]);
            glUniform1f(glGetUniformLocation(phongShader.ID, "uShininess"), planetShininess[i]);
            sphereMesh.Draw();
        }

        // 4) Bulan (Mengorbit Bumi)
        glBindTexture(GL_TEXTURE_2D, texMoon);
        phongShader.setMat4("model", solarSystem.moonModelMatrix);
        glUniform1f(glGetUniformLocation(phongShader.ID, "uSpecularStrength"), 0.08f);
        glUniform1f(glGetUniformLocation(phongShader.ID, "uShininess"), 8.0f);
        sphereMesh.Draw();

        // 5) Stasiun Luar Angkasa (Mengorbit Bumi dengan kemiringan 40 derajat)
        glBindTexture(GL_TEXTURE_2D, texStation);
        phongShader.setMat4("model", solarSystem.stationModelMatrix);
        glUniform1f(glGetUniformLocation(phongShader.ID, "uSpecularStrength"), 0.90f); // Kilau logam tinggi
        glUniform1f(glGetUniformLocation(phongShader.ID, "uShininess"), 64.0f);
        stationMesh.Draw();

        // --- C. Render Cincin Orbit ---
        lineShader.use();
        lineShader.setMat4("projection", projection);
        lineShader.setMat4("view", view);
        lineShader.setMat4("model", glm::mat4(1.0f));
        lineShader.setVec3("uColor", glm::vec3(0.32f, 0.52f, 0.72f));

        for (int i = 0; i < 4; ++i) {
            orbitRings[i].Draw();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup Resources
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
    
    // Kamera menggunakan rawDeltaTime agar tetap bisa bergerak bebas meskipun simulasi di-pause
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::FORWARD, timer.rawDeltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::BACKWARD, timer.rawDeltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::LEFT, timer.rawDeltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::RIGHT, timer.rawDeltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::UP, timer.rawDeltaTime, isSprinting);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.ProcessKeyboard(CameraMovement::DOWN, timer.rawDeltaTime, isSprinting);
    }

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_P) {
        camera.ToggleProjectionMode();
    } else if (key == GLFW_KEY_L) {
        sunLightEnabled = !sunLightEnabled;
    } else if (key == GLFW_KEY_V) {
        vsyncEnabled = !vsyncEnabled;
        glfwSwapInterval(vsyncEnabled ? 1 : 0);
    } else if (key == GLFW_KEY_SPACE) {
        timer.TogglePause();
    } else if (key == GLFW_KEY_LEFT_BRACKET) {
        timer.SlowDown();
    } else if (key == GLFW_KEY_RIGHT_BRACKET) {
        timer.SpeedUp();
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