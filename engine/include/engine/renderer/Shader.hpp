#pragma once

#include <string>
#include <cstdint>

#include <glm/glm.hpp>

namespace Engine {

    /// @brief Compiles & links a GLSL shader program from files on disk.
    ///
    /// Usage:
    ///   Shader shader("assets/shaders/sprite.vert", "assets/shaders/sprite.frag");
    ///   shader.Bind();
    ///   shader.SetMat4("u_ViewProjection", camera.GetVP());
    class Shader {
    public:
        Shader(const std::string& vertexPath, const std::string& fragmentPath);
        ~Shader();

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        void Bind()   const;
        void Unbind() const;

        // ── Uniform setters ─────────────────────────────────────────
        void SetInt  (const std::string& name, int value)              const;
        void SetFloat(const std::string& name, float value)            const;
        void SetVec2 (const std::string& name, const glm::vec2& v)    const;
        void SetVec3 (const std::string& name, const glm::vec3& v)    const;
        void SetVec4 (const std::string& name, const glm::vec4& v)    const;
        void SetMat4 (const std::string& name, const glm::mat4& mat)  const;

        uint32_t GetID() const { return m_RendererID; }

    private:
        uint32_t m_RendererID = 0;

        static std::string  ReadFile(const std::string& path);
        static uint32_t     CompileShader(uint32_t type, const std::string& source);
        int                 GetUniformLocation(const std::string& name) const;
    };

} // namespace Engine
