#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <vector>
#include <cmath>

#include "camera.h"
#include "shader.h"

// Ukuran Window
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Instance Kamera
Camera camera(glm::vec3(0.0f, 18.0f, 34.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Deklarasi Callback
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window);

// Helper membuat geometri cincin orbit (GL_LINE_LOOP)
unsigned int createOrbitRingVAO(float radius, int segments, int& outVertexCount) {
    std::vector<float> vertices;
    for (int i = 0; i < segments; ++i) {
        float theta = 2.0f * 3.14159265f * float(i) / float(segments);
        vertices.push_back(radius * cosf(theta)); // X
        vertices.push_back(0.0f);                  // Y
        vertices.push_back(radius * sinf(theta)); // Z
    }
    outVertexCount = segments;

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    return VAO;
}

// Helper membuat kubus uji coba 3D
unsigned int createCubeVAO() {
    float vertices[] = {
        // Belakang
        -0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,
         0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f, -0.5f,
        // Depan
        -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,  0.5f,
         0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f, -0.5f,  0.5f,
        // Kiri
        -0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f, -0.5f,
        -0.5f, -0.5f, -0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,  0.5f,
        // Kanan
         0.5f,  0.5f,  0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,  0.5f,
        // Bawah
        -0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f, -0.5f,
        // Atas
        -0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f,  0.5f,
         0.5f,  0.5f,  0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f, -0.5f
    };

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    return VAO;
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

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mini Solar System - Tahap 1 (Camera & Projection)", NULL, NULL);
    if (!window) {
        std::cerr << "Gagal membuat window GLFW" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // Registrasi Callback
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    // Tangkap kursor mouse untuk kontrol kamera FPS/Free-look
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // 2. Inisialisasi GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Gagal menginisialisasi GLAD" << std::endl;
        return -1;
    }

    // Aktifkan Depth Testing
    glEnable(GL_DEPTH_TEST);

    // 3. Muat Shader Dasar
    Shader basicShader("shaders/basic.vert", "shaders/basic.frag");

    // 4. Siapkan Objek Uji Coba (Kubus & 4 Cincin Orbit)
    unsigned int cubeVAO = createCubeVAO();

    float orbitRadii[4] = { 9.0f, 13.0f, 18.0f, 23.0f };
    unsigned int orbitVAOs[4];
    int orbitVertexCounts[4];
    for (int i = 0; i < 4; ++i) {
        orbitVAOs[i] = createOrbitRingVAO(orbitRadii[i], 96, orbitVertexCounts[i]);
    }

    // Warna penanda sementara untuk 4 planet (Merkurius, Venus, Bumi, Mars)
    glm::vec3 planetColors[4] = {
        glm::vec3(0.7f, 0.7f, 0.7f), // Merkurius
        glm::vec3(0.9f, 0.7f, 0.3f), // Venus
        glm::vec3(0.2f, 0.5f, 1.0f), // Bumi
        glm::vec3(0.9f, 0.3f, 0.2f)  // Mars
    };

    // 5. Render Loop Utama
    while (!glfwWindowShouldClose(window)) {
        // Hitung deltaTime
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Input Keyboard Kontinu
        processInput(window);

        // Bersihkan layar (warna biru gelap ruang angkasa / blueprint)
        if (camera.Mode == ProjectionMode::PERSPECTIVE) {
            glClearColor(0.04f, 0.05f, 0.09f, 1.0f);
        } else {
            glClearColor(0.05f, 0.12f, 0.22f, 1.0f); // Nuansa biru blueprint saat Ortho
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Update Judul Window dengan Info Mode Proyeksi
        std::string modeStr = (camera.Mode == ProjectionMode::PERSPECTIVE) ? "PERSPECTIVE" : "ORTHOGRAPHIC (Blueprint)";
        std::string title = "Mini Solar System [Tahap 1] | Mode (P): " + modeStr + " | WASD+QE + Mouse + Scroll";
        glfwSetWindowTitle(window, title.c_str());

        // Aktifkan Shader & Kirim Matriks View + Projection
        basicShader.use();

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        float aspect = (height > 0) ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;

        glm::mat4 projection = camera.GetProjectionMatrix(aspect);
        glm::mat4 view = camera.GetViewMatrix();

        basicShader.setMat4("projection", projection);
        basicShader.setMat4("view", view);

        // Gambar Matahari di Pusat (0, 0, 0)
        glBindVertexArray(cubeVAO);
        glm::mat4 sunModel = glm::scale(glm::mat4(1.0f), glm::vec3(3.5f));
        basicShader.setMat4("model", sunModel);
        basicShader.setVec3("uColor", glm::vec3(1.0f, 0.85f, 0.1f));
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // Gambar 4 Cincin Orbit & 4 Kubus Penanda Planet
        for (int i = 0; i < 4; ++i) {
            // Gambar Cincin Orbit
            glBindVertexArray(orbitVAOs[i]);
            basicShader.setMat4("model", glm::mat4(1.0f));
            basicShader.setVec3("uColor", glm::vec3(0.35f, 0.55f, 0.75f));
            glDrawArrays(GL_LINE_LOOP, 0, orbitVertexCounts[i]);

            // Gambar Kubus Planet Statis di Sumbu X pada Radius Masing-masing
            glBindVertexArray(cubeVAO);
            glm::mat4 planetModel = glm::translate(glm::mat4(1.0f), glm::vec3(orbitRadii[i], 0.0f, 0.0f));
            planetModel = glm::scale(planetModel, glm::vec3(1.2f));
            basicShader.setMat4("model", planetModel);
            basicShader.setVec3("uColor", planetColors[i]);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &cubeVAO);
    for (int i = 0; i < 4; ++i) {
        glDeleteVertexArrays(1, &orbitVAOs[i]);
    }
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    bool isSprinting = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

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
    // Toggle Proyeksi P (sekali tekan, tidak berulang saat ditahan)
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
    float yoffset = lastY - ypos; // Dibalik karena koordinat Y layar dari bawah ke atas
    lastX = xpos;
    lastY = ypos;
    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}
