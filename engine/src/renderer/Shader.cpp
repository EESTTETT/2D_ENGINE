#include "engine/renderer/Shader.hpp"
#include "engine/core/Logger.hpp"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>

namespace Engine {

    // ─── Read a text file into a string ─────────────────────────────
    std::string Shader::ReadFile(const std::string& path) {
        std::ifstream file(path, std::ios::in);
        if (!file.is_open()) {
            LOG_ERROR("Shader::ReadFile — could not open \"%s\"", path.c_str());
            return "";
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    // ─── Compile a single shader stage ──────────────────────────────
    uint32_t Shader::CompileShader(uint32_t type, const std::string& source) {
        uint32_t id = glCreateShader(type);
        const char* src = source.c_str();
        glShaderSource(id, 1, &src, nullptr);
        glCompileShader(id);

        int success = 0;
        glGetShaderiv(id, GL_COMPILE_STATUS, &success);
        if (!success) {
            char infoLog[512];
            glGetShaderInfoLog(id, sizeof(infoLog), nullptr, infoLog);
            const char* typeName = (type == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT";
            LOG_ERROR("Shader compilation failed (%s):\n%s", typeName, infoLog);
            glDeleteShader(id);
            return 0;
        }
        return id;
    }

    // ─── Constructor ────────────────────────────────────────────────
    Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath) {
        std::string vertSrc = ReadFile(vertexPath);
        std::string fragSrc = ReadFile(fragmentPath);

        uint32_t vert = CompileShader(GL_VERTEX_SHADER,   vertSrc);
        uint32_t frag = CompileShader(GL_FRAGMENT_SHADER, fragSrc);

        m_RendererID = glCreateProgram();
        glAttachShader(m_RendererID, vert);
        glAttachShader(m_RendererID, frag);
        glLinkProgram(m_RendererID);

        int success = 0;
        glGetProgramiv(m_RendererID, GL_LINK_STATUS, &success);
        if (!success) {
            char infoLog[512];
            glGetProgramInfoLog(m_RendererID, sizeof(infoLog), nullptr, infoLog);
            LOG_ERROR("Shader program linking failed:\n%s", infoLog);
        } else {
            LOG_INFO("Shader linked: %s + %s", vertexPath.c_str(), fragmentPath.c_str());
        }

        glDeleteShader(vert);
        glDeleteShader(frag);
    }

    Shader::~Shader() {
        glDeleteProgram(m_RendererID);
    }

    void Shader::Bind()   const { glUseProgram(m_RendererID); }
    void Shader::Unbind() const { glUseProgram(0); }

    // ─── Uniform helpers ────────────────────────────────────────────
    int Shader::GetUniformLocation(const std::string& name) const {
        int loc = glGetUniformLocation(m_RendererID, name.c_str());
        if (loc == -1) {
            LOG_WARN("Uniform \"%s\" not found (may be optimised away)", name.c_str());
        }
        return loc;
    }

    void Shader::SetInt  (const std::string& n, int v)              const { glUniform1i (GetUniformLocation(n), v); }
    void Shader::SetFloat(const std::string& n, float v)            const { glUniform1f (GetUniformLocation(n), v); }
    void Shader::SetVec2 (const std::string& n, const glm::vec2& v) const { glUniform2fv(GetUniformLocation(n), 1, glm::value_ptr(v)); }
    void Shader::SetVec3 (const std::string& n, const glm::vec3& v) const { glUniform3fv(GetUniformLocation(n), 1, glm::value_ptr(v)); }
    void Shader::SetVec4 (const std::string& n, const glm::vec4& v) const { glUniform4fv(GetUniformLocation(n), 1, glm::value_ptr(v)); }
    void Shader::SetMat4 (const std::string& n, const glm::mat4& m) const { glUniformMatrix4fv(GetUniformLocation(n), 1, GL_FALSE, glm::value_ptr(m)); }

} // namespace Engine
