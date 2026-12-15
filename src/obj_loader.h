#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>
#include <algorithm>
#include <cmath>

#include "mesh.h"

namespace ObjLoader {

struct IndexKey {
    int v, vt, vn;
    bool operator==(const IndexKey& other) const {
        return v == other.v && vt == other.vt && vn == other.vn;
    }
};

struct IndexKeyHash {
    std::size_t operator()(const IndexKey& k) const {
        std::size_t h1 = std::hash<int>{}(k.v);
        std::size_t h2 = std::hash<int>{}(k.vt);
        std::size_t h3 = std::hash<int>{}(k.vn);
        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

inline int fixIndex(int idx, int listSize) {
    if (idx > 0) return idx - 1;
    if (idx < 0) return listSize + idx;
    return -1;
}

inline IndexKey parseFaceToken(const std::string& token, int vSize, int vtSize, int vnSize) {
    int vIdx = 0, vtIdx = 0, vnIdx = 0;
    size_t firstSlash = token.find('/');
    if (firstSlash == std::string::npos) {
        vIdx = std::stoi(token);
    } else {
        vIdx = std::stoi(token.substr(0, firstSlash));
        size_t secondSlash = token.find('/', firstSlash + 1);
        if (secondSlash == std::string::npos) {
            std::string vtStr = token.substr(firstSlash + 1);
            if (!vtStr.empty()) vtIdx = std::stoi(vtStr);
        } else {
            std::string vtStr = token.substr(firstSlash + 1, secondSlash - firstSlash - 1);
            std::string vnStr = token.substr(secondSlash + 1);
            if (!vtStr.empty()) vtIdx = std::stoi(vtStr);
            if (!vnStr.empty()) vnIdx = std::stoi(vnStr);
        }
    }
    return { fixIndex(vIdx, vSize), fixIndex(vtIdx, vtSize), fixIndex(vnIdx, vnSize) };
}

inline Mesh LoadOBJ(const std::string& filepath, bool normalizeToUnitRadius = true) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "ERROR::OBJ_LOADER: Gagal membuka file " << filepath << std::endl;
        return Mesh();
    }

    std::vector<glm::vec3> tempPositions;
    std::vector<glm::vec2> tempTexCoords;
    std::vector<glm::vec3> tempNormals;

    std::vector<Vertex> outVertices;
    std::vector<unsigned int> outIndices;
    std::unordered_map<IndexKey, unsigned int, IndexKeyHash> uniqueVertices;

    bool hasFileNormals = false;
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            glm::vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            tempPositions.push_back(pos);
        } else if (prefix == "vt") {
            glm::vec2 uv;
            iss >> uv.x >> uv.y;
            tempTexCoords.push_back(uv);
        } else if (prefix == "vn") {
            glm::vec3 norm;
            iss >> norm.x >> norm.y >> norm.z;
            tempNormals.push_back(glm::normalize(norm));
            hasFileNormals = true;
        } else if (prefix == "f") {
            std::vector<IndexKey> faceKeys;
            std::string token;
            while (iss >> token) {
                faceKeys.push_back(parseFaceToken(
                    token,
                    static_cast<int>(tempPositions.size()),
                    static_cast<int>(tempTexCoords.size()),
                    static_cast<int>(tempNormals.size())
                ));
            }

            if (faceKeys.size() < 3) continue;

            for (size_t i = 1; i + 1 < faceKeys.size(); ++i) {
                IndexKey tri[3] = { faceKeys[0], faceKeys[i], faceKeys[i + 1] };
                for (int k = 0; k < 3; ++k) {
                    const IndexKey& key = tri[k];
                    auto it = uniqueVertices.find(key);
                    if (it != uniqueVertices.end()) {
                        outIndices.push_back(it->second);
                    } else {
                        Vertex vert{};
                        if (key.v >= 0 && key.v < static_cast<int>(tempPositions.size()))
                            vert.Position = tempPositions[key.v];
                        if (key.vt >= 0 && key.vt < static_cast<int>(tempTexCoords.size()))
                            vert.TexCoords = tempTexCoords[key.vt];
                        if (key.vn >= 0 && key.vn < static_cast<int>(tempNormals.size()))
                            vert.Normal = tempNormals[key.vn];

                        unsigned int newIndex = static_cast<unsigned int>(outVertices.size());
                        outVertices.push_back(vert);
                        uniqueVertices[key] = newIndex;
                        outIndices.push_back(newIndex);
                    }
                }
            }
        }
    }

    // Normalisasi posisi model agar pusatnya di (0,0,0) dan radius maksimumnya = 1.0
    if (normalizeToUnitRadius && !outVertices.empty()) {
        glm::vec3 minB = outVertices[0].Position;
        glm::vec3 maxB = outVertices[0].Position;
        for (const auto& v : outVertices) {
            minB = glm::min(minB, v.Position);
            maxB = glm::max(maxB, v.Position);
        }
        glm::vec3 center = (minB + maxB) * 0.5f;
        float maxRadius = 0.0f;
        for (auto& v : outVertices) {
            v.Position -= center;
            maxRadius = std::max(maxRadius, glm::length(v.Position));
        }
        if (maxRadius > 0.0001f) {
            for (auto& v : outVertices) {
                v.Position /= maxRadius;
            }
        }
    }

    // Generasi smooth normals jika .obj tidak memiliki vn
    if (!hasFileNormals && !outVertices.empty()) {
        for (auto& v : outVertices) v.Normal = glm::vec3(0.0f);
        for (size_t i = 0; i + 2 < outIndices.size(); i += 3) {
            unsigned int i0 = outIndices[i];
            unsigned int i1 = outIndices[i + 1];
            unsigned int i2 = outIndices[i + 2];

            glm::vec3 e1 = outVertices[i1].Position - outVertices[i0].Position;
            glm::vec3 e2 = outVertices[i2].Position - outVertices[i0].Position;
            glm::vec3 faceNormal = glm::cross(e1, e2);

            outVertices[i0].Normal += faceNormal;
            outVertices[i1].Normal += faceNormal;
            outVertices[i2].Normal += faceNormal;
        }
        for (auto& v : outVertices) {
            if (glm::length(v.Normal) > 0.0001f)
                v.Normal = glm::normalize(v.Normal);
            else
                v.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
        }
    }

    std::cout << "OBJ Loaded: " << filepath
              << " (" << outVertices.size() << " vertices, "
              << outIndices.size() / 3 << " triangles)" << std::endl;

    return Mesh(std::move(outVertices), std::move(outIndices));
}
} // namespace ObjLoader