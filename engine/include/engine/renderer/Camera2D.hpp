#pragma once

#include <glm/glm.hpp>

namespace Engine {

    /// @brief 2D ортографическая камера для видов сверху и сбоку.
    ///
    /// Хранит матрицы вида (View) и проекции (Projection); итоговая матрица VP
    /// передаётся в шейдеры как `u_ViewProjection`.
    class Camera2D {
    public:
        /// Создать камеру с ортографической областью видимости (в мировых единицах).
        Camera2D(float left, float right, float bottom, float top);

        /// Обновить проекцию (например, при изменении размера окна).
        void SetProjection(float left, float right, float bottom, float top);

        // Трансформация
        const glm::vec3& GetPosition() const { return m_Position; }
        void  SetPosition(const glm::vec3& pos);

        float GetRotation() const { return m_Rotation; }
        void  SetRotation(float degrees);

        float GetZoom() const { return m_Zoom; }
        void  SetZoom(float zoom);

        // Матрицы
        const glm::mat4& GetProjectionMatrix()     const { return m_Projection; }
        const glm::mat4& GetViewMatrix()           const { return m_View;       }
        const glm::mat4& GetViewProjectionMatrix()  const { return m_ViewProjection; }

    private:
        void RecalculateViewMatrix();

        glm::mat4 m_Projection{1.0f};
        glm::mat4 m_View{1.0f};
        glm::mat4 m_ViewProjection{1.0f};

        glm::vec3 m_Position = {0.0f, 0.0f, 0.0f};
        float     m_Rotation = 0.0f;   // градусы
        float     m_Zoom     = 1.0f;
    };

} // namespace Engine
