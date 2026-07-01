#include "renderer.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << path << std::endl;
        return "";
    }
    std::stringstream buf;
    buf << file.rdbuf();
    return buf.str();
}

GLuint compileShaderStage(GLenum type, const std::string& source) {
    GLuint shader = gl::CreateShader(type);
    const char* src = source.c_str();
    gl::ShaderSource(shader, 1, &src, nullptr);
    gl::CompileShader(shader);

    GLint success;
    gl::GetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char info[1024];
        gl::GetShaderInfoLog(shader, 1024, nullptr, info);
        std::cerr << "Shader compile error (" << (type == GL_VERTEX_SHADER ? "vertex" : "fragment") << "):\n" << info << std::endl;
        gl::DeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint linkProgram(GLuint vs, GLuint fs) {
    GLuint prog = gl::CreateProgram();
    gl::AttachShader(prog, vs);
    gl::AttachShader(prog, fs);
    gl::LinkProgram(prog);

    GLint success;
    gl::GetProgramiv(prog, GL_LINK_STATUS, &success);
    if (!success) {
        char info[1024];
        gl::GetProgramInfoLog(prog, 1024, nullptr, info);
        std::cerr << "Program link error:\n" << info << std::endl;
        gl::DeleteProgram(prog);
        return 0;
    }
    return prog;
}

Shader::~Shader() { release(); }

Shader::Shader(Shader&& other) noexcept : m_id(other.m_id) { other.m_id = 0; }

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) { release(); m_id = other.m_id; other.m_id = 0; }
    return *this;
}

void Shader::release() {
    if (m_id) { gl::DeleteProgram(m_id); m_id = 0; }
}

bool Shader::compile(const std::string& vertexPath, const std::string& fragmentPath) {
    release();
    std::string vsSrc = readFile(vertexPath);
    std::string fsSrc = readFile(fragmentPath);
    if (vsSrc.empty() || fsSrc.empty()) return false;

    GLuint vs = compileShaderStage(GL_VERTEX_SHADER, vsSrc);
    GLuint fs = compileShaderStage(GL_FRAGMENT_SHADER, fsSrc);
    if (!vs || !fs) {
        if (vs) gl::DeleteShader(vs);
        if (fs) gl::DeleteShader(fs);
        return false;
    }

    m_id = linkProgram(vs, fs);
    gl::DeleteShader(vs);
    gl::DeleteShader(fs);
    return m_id != 0;
}

void Shader::use() const { gl::UseProgram(m_id); }

void Shader::setInt(const std::string& name, int value) const {
    gl::Uniform1i(gl::GetUniformLocation(m_id, name.c_str()), value);
}
void Shader::setFloat(const std::string& name, float value) const {
    gl::Uniform1f(gl::GetUniformLocation(m_id, name.c_str()), value);
}
void Shader::setVec2(const std::string& name, const glm::vec2& v) const {
    gl::Uniform2f(gl::GetUniformLocation(m_id, name.c_str()), v.x, v.y);
}
void Shader::setVec3(const std::string& name, const glm::vec3& v) const {
    gl::Uniform3f(gl::GetUniformLocation(m_id, name.c_str()), v.x, v.y, v.z);
}
void Shader::setVec4(const std::string& name, const glm::vec4& v) const {
    gl::Uniform4f(gl::GetUniformLocation(m_id, name.c_str()), v.x, v.y, v.z, v.w);
}
void Shader::setMat4(const std::string& name, const glm::mat4& m) const {
    gl::UniformMatrix4fv(gl::GetUniformLocation(m_id, name.c_str()), 1, GL_FALSE, &m[0][0]);
}
void Shader::setMat3(const std::string& name, const glm::mat3& m) const {
    gl::UniformMatrix3fv(gl::GetUniformLocation(m_id, name.c_str()), 1, GL_FALSE, &m[0][0]);
}

// ShadowMap
ShadowMap::ShadowMap(int width, int height) : m_width(width), m_height(height) {
    gl::GenFramebuffers(1, &m_fbo);
    gl::GenTextures(1, &m_depthTexture);

    gl::BindTexture(GL_TEXTURE_2D, m_depthTexture);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = {1.0f, 1.0f, 1.0f, 1.0f};
    gl::TexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    gl::BindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depthTexture, 0);
    gl::DrawBuffers(0, nullptr);
    gl::ReadBuffer(GL_NONE);

    if (gl::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Shadow map framebuffer incomplete!" << std::endl;
    }

    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::BindTexture(GL_TEXTURE_2D, 0);
}

ShadowMap::~ShadowMap() {
    if (m_depthTexture) gl::DeleteTextures(1, &m_depthTexture);
    if (m_fbo) gl::DeleteFramebuffers(1, &m_fbo);
}

void ShadowMap::bind() const {
    gl::Viewport(0, 0, m_width, m_height);
    gl::BindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    gl::Clear(GL_DEPTH_BUFFER_BIT);
}

void ShadowMap::unbind() const {
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ShadowMap::bindTexture(int unit) const {
    gl::ActiveTexture(GL_TEXTURE0 + unit);
    gl::BindTexture(GL_TEXTURE_2D, m_depthTexture);
}
