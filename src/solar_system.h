#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

struct PlanetBody {
    float orbitRadius;
    float orbitSpeed;
    float orbitAngle;
    float rotationSpeed;
    float rotationAngle;
    float axialTiltDeg;
    float scale;
    glm::vec3 currentPos;
    glm::mat4 modelMatrix;
};

class SolarSystem {
public:
    std::vector<PlanetBody> planets; // 0: Merkurius, 1: Venus, 2: Bumi, 3: Mars
    float sunRotationAngle = 0.0f;

    // Parameter satelit Bumi
    float moonOrbitAngle = 0.0f;
    float moonSelfAngle = 0.0f;
    glm::mat4 moonModelMatrix{1.0f};

    float stationOrbitAngle = 0.0f;
    glm::mat4 stationModelMatrix{1.0f};

    SolarSystem() {
        // Radius orbit: 9, 13, 18, 23 (tidak tumpang tindih)
        planets = {
            // Radius, OrbitSpd, InitAngle, RotSpd, InitRot, TiltDeg, Scale
            {  9.0f, 1.35f, 0.3f,  0.60f, 0.0f,  0.03f, 0.70f, glm::vec3(0.0f), glm::mat4(1.0f) }, // Merkurius
            { 13.0f, 0.95f, 1.8f, -0.35f, 0.0f, 177.3f, 1.05f, glm::vec3(0.0f), glm::mat4(1.0f) }, // Venus (retrograde)
            { 18.0f, 0.65f, 3.4f,  1.80f, 0.0f, 23.44f, 1.25f, glm::vec3(0.0f), glm::mat4(1.0f) }, // Bumi
            { 23.0f, 0.45f, 5.0f,  1.70f, 0.0f, 25.19f, 0.92f, glm::vec3(0.0f), glm::mat4(1.0f) }  // Mars
        };
        Update(0.0f);
    }

    void Update(float simDt) {
        sunRotationAngle += 0.25f * simDt;

        // 1. Update 4 Planet Utama
        for (auto& p : planets) {
            p.orbitAngle += p.orbitSpeed * simDt;
            p.rotationAngle += p.rotationSpeed * simDt;

            p.currentPos = glm::vec3(
                p.orbitRadius * cosf(p.orbitAngle),
                0.0f,
                p.orbitRadius * sinf(p.orbitAngle)
            );

            glm::mat4 model(1.0f);
            model = glm::translate(model, p.currentPos);
            model = glm::rotate(model, glm::radians(p.axialTiltDeg), glm::vec3(0.0f, 0.0f, 1.0f));
            model = glm::rotate(model, p.rotationAngle, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::scale(model, glm::vec3(p.scale));
            p.modelMatrix = model;
        }

        // 2. Hierarki Bumi -> Bulan & Stasiun Luar Angkasa
        const glm::vec3& earthPos = planets[2].currentPos;
        glm::mat4 earthFrame = glm::translate(glm::mat4(1.0f), earthPos);

        // Bulan mengorbit Bumi (radius lokal 2.4)
        moonOrbitAngle += 2.6f * simDt;
        moonSelfAngle += 1.2f * simDt;
        glm::vec3 moonLocalPos(2.4f * cosf(moonOrbitAngle), 0.15f * sinf(moonOrbitAngle), 2.4f * sinf(moonOrbitAngle));

        glm::mat4 moonLocal(1.0f);
        moonLocal = glm::translate(moonLocal, moonLocalPos);
        moonLocal = glm::rotate(moonLocal, moonSelfAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        moonLocal = glm::scale(moonLocal, glm::vec3(0.34f));
        moonModelMatrix = earthFrame * moonLocal;

        // Stasiun Luar Angkasa mengorbit Bumi dengan bidang orbit miring 40 derajat
        stationOrbitAngle += 3.8f * simDt;
        glm::mat4 stationOrbitPlane = glm::rotate(earthFrame, glm::radians(40.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        glm::vec3 stationLocalPos(1.75f * cosf(stationOrbitAngle), 0.0f, 1.75f * sinf(stationOrbitAngle));

        glm::mat4 stationLocal(1.0f);
        stationLocal = glm::translate(stationLocal, stationLocalPos);
        stationLocal = glm::rotate(stationLocal, -stationOrbitAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        stationLocal = glm::scale(stationLocal, glm::vec3(0.42f));
        stationModelMatrix = stationOrbitPlane * stationLocal;
    }

    glm::mat4 GetSunModelMatrix() const {
        glm::mat4 model(1.0f);
        model = glm::rotate(model, sunRotationAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(3.6f));
        return model;
    }
};