#pragma once

#include <glm/glm.hpp>

namespace Engine {

    // ортографическая 2D-камера: переводит мировые координаты объектов в экранные
    class Camera2D {
    public:
        // задает границы видимой области мира (слева, справа, снизу, сверху)
        Camera2D(float left, float right, float bottom, float top);

        // обновляет пропорции области видимости при изменении размеров окна или вьюпорта
        void SetProjection(float left, float right, float bottom, float top);

        // позиция, поворот и масштаб (зум) камеры
        const glm::vec3& GetPosition() const { return m_Position; }
        void  SetPosition(const glm::vec3& pos);

        float GetRotation() const { return m_Rotation; }
        void  SetRotation(float degrees);

        float GetZoom() const { return m_Zoom; }
        void  SetZoom(float zoom);



        // готовые матрицы для передачи в вершинный шейдер и для перевода координат мыши
        const glm::mat4& GetProjectionMatrix()     const { return m_Projection; }
        const glm::mat4& GetViewMatrix()           const { return m_View;       }
        const glm::mat4& GetViewProjectionMatrix()  const { return m_ViewProjection; }





    private:
        // пересчитывает матрицу вида и общую матрицу ViewProjection после любого сдвига или зума
        void RecalculateViewMatrix();

        glm::mat4 m_Projection{1.0f};
        glm::mat4 m_View{1.0f};
        glm::mat4 m_ViewProjection{1.0f};

        glm::vec3 m_Position = {0.0f, 0.0f, 0.0f};
        float     m_Rotation = 0.0f;   // угол наклона камеры в градусах
        float     m_Zoom     = 1.0f;   // коэффициент приближения (1.0 = стандартный масштаб)
    };

}
