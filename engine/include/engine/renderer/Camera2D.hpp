#pragma once

#include <glm/glm.hpp>

namespace Engine {

    /// @brief 2D orthographic camera for top-down / side-scroll views.
    ///
    /// Maintains View and Projection matrices; the combined VP matrix is
    /// passed to shaders as `u_ViewProjection`.
    class Camera2D {
    public:
        /// Construct with an orthographic frustum (in world units).
        Camera2D(float left, float right, float bottom, float top);

        /// Update the projection (e.g. on window resize).
        void SetProjection(float left, float right, float bottom, float top);

        // ── Transform ───────────────────────────────────────────────
        const glm::vec3& GetPosition() const { return m_Position; }
        void  SetPosition(const glm::vec3& pos);

        float GetRotation() const { return m_Rotation; }
        void  SetRotation(float degrees);

        float GetZoom() const { return m_Zoom; }
        void  SetZoom(float zoom);

        // ── Matrices ────────────────────────────────────────────────
        const glm::mat4& GetProjectionMatrix()     const { return m_Projection; }
        const glm::mat4& GetViewMatrix()           const { return m_View;       }
        const glm::mat4& GetViewProjectionMatrix()  const { return m_ViewProjection; }

    private:
        void RecalculateViewMatrix();

        glm::mat4 m_Projection{1.0f};
        glm::mat4 m_View{1.0f};
        glm::mat4 m_ViewProjection{1.0f};

        glm::vec3 m_Position = {0.0f, 0.0f, 0.0f};
        float     m_Rotation = 0.0f;   // degrees
        float     m_Zoom     = 1.0f;
    };

} // namespace Engine
