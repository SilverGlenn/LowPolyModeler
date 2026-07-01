#include "mesh.hpp"
#include "gl_core.hpp"
#include <cstddef>

glm::vec3 computeFaceNormal(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2) {
    return glm::normalize(glm::cross(v1 - v0, v2 - v0));
}

GpuMesh::~GpuMesh() { release(); }

GpuMesh::GpuMesh(GpuMesh&& other) noexcept
    : vao(other.vao), vbo(other.vbo), ebo(other.ebo),
      indexed(other.indexed), vertexCount(other.vertexCount), indexCount(other.indexCount) {
    other.reset();
}

GpuMesh& GpuMesh::operator=(GpuMesh&& other) noexcept {
    if (this != &other) {
        release();
        vao = other.vao; vbo = other.vbo; ebo = other.ebo;
        indexed = other.indexed;
        vertexCount = other.vertexCount; indexCount = other.indexCount;
        other.reset();
    }
    return *this;
}

void GpuMesh::reset() {
    vao = 0; vbo = 0; ebo = 0;
    indexed = false;
    vertexCount = 0; indexCount = 0;
}

void GpuMesh::release() {
    if (ebo) { gl::DeleteBuffers(1, &ebo); ebo = 0; }
    if (vbo) { gl::DeleteBuffers(1, &vbo); vbo = 0; }
    if (vao) { gl::DeleteVertexArrays(1, &vao); vao = 0; }
    vertexCount = 0; indexCount = 0;
}

void GpuMesh::upload(const std::vector<Vertex>& vertices) {
    release();
    indexed = false;
    vertexCount = static_cast<uint32_t>(vertices.size());

    gl::GenVertexArrays(1, &vao);
    gl::GenBuffers(1, &vbo);
    gl::BindVertexArray(vao);
    gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
    gl::BufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    // position
    gl::EnableVertexAttribArray(0);
    gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    // color
    gl::EnableVertexAttribArray(1);
    gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));
    // normal
    gl::EnableVertexAttribArray(2);
    gl::VertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    gl::BindVertexArray(0);
}

void GpuMesh::uploadIndexed(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices) {
    release();
    indexed = true;
    vertexCount = static_cast<uint32_t>(vertices.size());
    indexCount = static_cast<uint32_t>(indices.size());

    gl::GenVertexArrays(1, &vao);
    gl::GenBuffers(1, &vbo);
    gl::GenBuffers(1, &ebo);
    gl::BindVertexArray(vao);

    gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
    gl::BufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    gl::BufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(), GL_STATIC_DRAW);

    gl::EnableVertexAttribArray(0);
    gl::VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    gl::EnableVertexAttribArray(1);
    gl::VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));
    gl::EnableVertexAttribArray(2);
    gl::VertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    gl::BindVertexArray(0);
}

void GpuMesh::updateVertices(const std::vector<Vertex>& vertices) {
    if (!vbo || vertices.size() != vertexCount) {
        upload(vertices);
        return;
    }
    gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
    gl::BufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(Vertex), vertices.data());
    gl::BindBuffer(GL_ARRAY_BUFFER, 0);
}

void GpuMesh::bind() const {
    gl::BindVertexArray(vao);
}

void GpuMesh::draw() const {
    bind();
    if (indexed) {
        gl::DrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
    } else {
        gl::DrawArrays(GL_TRIANGLES, 0, vertexCount);
    }
}

void GpuMesh::drawLines() const {
    bind();
    gl::DrawArrays(GL_LINES, 0, vertexCount);
}

void GpuMesh::drawOutline() const {
    bind();
    gl::LineWidth(1.5f);
    if (indexed) {
        // Draw edges by rendering lines between triangle vertices
        for (uint32_t i = 0; i < indexCount; i += 3) {
            gl::DrawElements(GL_LINE_LOOP, 3, GL_UNSIGNED_INT, (void*)(i * sizeof(uint32_t)));
        }
    } else {
        for (uint32_t i = 0; i < vertexCount; i += 3) {
            gl::DrawArrays(GL_LINE_LOOP, i, 3);
        }
    }
}
