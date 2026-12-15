#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

enum class CameraMovement {FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN};
enum class ProjectionMode {PERSPECTIVE, ORTHOGRAPHIC};

class Camera {
public:
    // Atribut Posisi & Orientasi Kamera
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    // Sudut Euler
    float Yaw;
    float Pitch;

    // Opsi Pergerakan & Zoom
    float MovementSpeed;
    float MouseSensitivity;
    float Fov;
    float OrthoSize;

    // Status Proyeksi
    ProjectionMode Mode;
    Camera(glm::vec3 position = glm::vec3(0.0f, 18.0f, 32.0f),
           glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
           float yaw = -90.0f,
           float pitch = -28.0f): 
        Front(glm::vec3(0.0f, 0.0f, -1.0f)),
        MovementSpeed(15.0f),
        MouseSensitivity(0.1f),
        Fov(45.0f),
        OrthoSize(26.0f),
        Mode(ProjectionMode::PERSPECTIVE) {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    // Matriks View menggunakan glm::lookAt
    glm::mat4 GetViewMatrix() const {
        return glm::lookAt(Position, Position + Front, Up);
    }

    // Matriks Projection (Perspective atau Orthographic)
    glm::mat4 GetProjectionMatrix(float aspectRatio) const {
        if (Mode == ProjectionMode::PERSPECTIVE) {
            return glm::perspective(glm::radians(Fov), aspectRatio, 0.1f, 300.0f);
        } else {
            float halfW = OrthoSize * aspectRatio;
            float halfH = OrthoSize;
            return glm::ortho(-halfW, halfW, -halfH, halfH, -150.0f, 300.0f);
        }
    }

    // Toggle mode proyeksi (Tombol P) -> Otomatis atur sudut isometrik blueprint saat Ortho
    void ToggleProjectionMode() {
        if (Mode == ProjectionMode::PERSPECTIVE) {
            Mode = ProjectionMode::ORTHOGRAPHIC;
            // Set sudut pandang isometrik atas-serong untuk tampilan blueprint tata surya
            Position = glm::vec3(28.0f, 32.0f, 28.0f);
            Yaw = -135.0f;
            Pitch = -38.0f;
            OrthoSize = 26.0f;
            updateCameraVectors();
        } else {
            Mode = ProjectionMode::PERSPECTIVE;
        }
    }

    // Navigasi Keyboard (WASD + QE + Shift Sprint)
    void ProcessKeyboard(CameraMovement direction, float deltaTime, bool isSprinting = false) {
        float velocity = MovementSpeed * (isSprinting ? 2.5f : 1.0f) * deltaTime;

        if (direction == CameraMovement::FORWARD)
            Position += Front * velocity;
        if (direction == CameraMovement::BACKWARD)
            Position -= Front * velocity;
        if (direction == CameraMovement::LEFT)
            Position -= Right * velocity;
        if (direction == CameraMovement::RIGHT)
            Position += Right * velocity;
        if (direction == CameraMovement::UP)
            Position += WorldUp * velocity;
        if (direction == CameraMovement::DOWN)
            Position -= WorldUp * velocity;
    }

    // Rotasi Arah Pandang Mouse (Yaw & Pitch dengan Clamping)
    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true) {
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;

        Yaw += xoffset;
        Pitch += yoffset;

        // Pembatasan pitch agar kamera tidak terbalik (gimbal flip)
        if (constrainPitch) {
            Pitch = std::clamp(Pitch, -89.0f, 89.0f);
        }

        updateCameraVectors();
    }

    // Kontrol Zoom via Scroll Mouse (Mengubah FOV atau OrthoSize)
    void ProcessMouseScroll(float yoffset) {
        if (Mode == ProjectionMode::PERSPECTIVE) {
            Fov -= yoffset * 2.0f;
            Fov = std::clamp(Fov, 15.0f, 90.0f);
        } else {
            OrthoSize -= yoffset * 1.5f;
            OrthoSize = std::clamp(OrthoSize, 5.0f, 80.0f);
        }
    }

private:
    void updateCameraVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);

        Right = glm::normalize(glm::cross(Front, WorldUp));
        Up = glm::normalize(glm::cross(Right, Front));
    }
};