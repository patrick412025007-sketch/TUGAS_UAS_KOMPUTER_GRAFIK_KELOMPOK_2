#pragma once

#include <GLFW/glfw3.h>
#include <algorithm>

class FrameTimer {
public:
    float rawDeltaTime = 0.0f;
    float simDeltaTime = 0.0f;
    float timeScale = 1.0f;
    bool paused = false;
    int fps = 0;

    FrameTimer() {
        lastTime = static_cast<float>(glfwGetTime());
        fpsTimer = lastTime;
    }

    void Update() {
        float now = static_cast<float>(glfwGetTime());
        float dt = now - lastTime;
        lastTime = now;

        // Clamping maksimal 0.05 detik (anti-frame spike)
        if (dt > 0.05f) dt = 0.05f;
        if (dt < 0.0f) dt = 0.0f;

        rawDeltaTime = dt;
        simDeltaTime = paused ? 0.0f : (dt * timeScale);

        // Hitung FPS tiap 0.5 detik
        frameCount++;
        if (now - fpsTimer >= 0.5f) {
            fps = static_cast<int>(frameCount / (now - fpsTimer));
            frameCount = 0;
            fpsTimer = now;
        }
    }

    void TogglePause() {
        paused = !paused;
    }

    void SlowDown() {
        timeScale = std::max(0.1f, timeScale * 0.50f);
    }

    void SpeedUp() {
        timeScale = std::min(10.0f, timeScale * 1.50f);
    }

private:
    float lastTime = 0.0f;
    float fpsTimer = 0.0f;
    int frameCount = 0;
};