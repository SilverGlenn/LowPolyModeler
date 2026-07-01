#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <cstdint>

struct Vertex {
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 normal;
};

struct Face {
    uint32_t v0, v1, v2;
};

struct GpuMesh {
    unsigned int vao = 0;
    unsigned int vbo = 0;
    unsigned int ebo = 0;
    bool indexed = false;
    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;

    GpuMesh() = default;
    ~GpuMesh();
    GpuMesh(const GpuMesh&) = delete;
    GpuMesh& operator=(const GpuMesh&) = delete;
    GpuMesh(GpuMesh&& other) noexcept;
    GpuMesh& operator=(GpuMesh&& other) noexcept;

    void upload(const std::vector<Vertex>& vertices);
    void uploadIndexed(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
    void updateVertices(const std::vector<Vertex>& vertices);
    void bind() const;
    void draw() const;
    void drawLines() const;
    void drawOutline() const;
    void release();
private:
    void reset();
};

glm::vec3 computeFaceNormal(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2);
