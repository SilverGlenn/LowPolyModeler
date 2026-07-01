#pragma once

#include "gl_core.hpp"
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>
#include <memory>

class Shader {
public:
    Shader() = default;
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    bool compile(const std::string& vertexPath, const std::string& fragmentPath);
    void use() const;
    GLuint id() const { return m_id; }
    bool valid() const { return m_id != 0; }

    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec2(const std::string& name, const glm::vec2& v) const;
    void setVec3(const std::string& name, const glm::vec3& v) const;
    void setVec4(const std::string& name, const glm::vec4& v) const;
    void setMat4(const std::string& name, const glm::mat4& m) const;
    void setMat3(const std::string& name, const glm::mat3& m) const;

private:
    GLuint m_id = 0;
    void release();
};

class ShadowMap {
public:
    ShadowMap(int width = 2048, int height = 2048);
    ~ShadowMap();
    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;
    ShadowMap(ShadowMap&&) = delete;

    void bind() const;
    void unbind() const;
    void bindTexture(int unit) const;
    GLuint texture() const { return m_depthTexture; }
    int width() const { return m_width; }
    int height() const { return m_height; }

private:
    GLuint m_fbo = 0;
    GLuint m_depthTexture = 0;
    int m_width, m_height;
};

// Utility: read file, compile shader
std::string readFile(const std::string& path);
GLuint compileShaderStage(GLenum type, const std::string& source);
GLuint linkProgram(GLuint vs, GLuint fs);
