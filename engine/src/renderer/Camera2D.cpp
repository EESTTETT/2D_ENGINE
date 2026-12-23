#include "engine/renderer/Camera2D.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace Engine {

    // glm::ortho строит матрицу плоской 2D-проекции, переводящую область [left..right, bottom..top] в координаты экрана [-1..1]
    Camera2D::Camera2D(float left, float right, float bottom, float top)
        : m_Projection(glm::ortho(left, right, bottom, top, -1.0f, 1.0f))
    {
        RecalculateViewMatrix();
    }

    void Camera2D::SetProjection(float left, float right, float bottom, float top) {
        m_Projection = glm::ortho(left, right, bottom, top, -1.0f, 1.0f);
        RecalculateViewMatrix();
    }

    void Camera2D::SetPosition(const glm::vec3& pos) {
        m_Position = pos;
        RecalculateViewMatrix();
    }

    void Camera2D::SetRotation(float degrees) {
        m_Rotation = degrees;
        RecalculateViewMatrix();
    }

    void Camera2D::SetZoom(float zoom) {
        m_Zoom = zoom;
        RecalculateViewMatrix();
    }

    void Camera2D::RecalculateViewMatrix() {
        // собираем матрицу положения и поворота самой камеры в мире
        glm::mat4 transform = glm::translate(glm::mat4(1.0f), m_Position)
                             * glm::rotate(glm::mat4(1.0f),
                                           glm::radians(m_Rotation),
                                           glm::vec3(0, 0, 1));

        // когда камера сдвигается вправо, весь мир на экране должен сдвинуться влево, поэтому берем обратную матрицу glm::inverse
        m_View = glm::inverse(transform);

        // умножаем проекцию на коэффициент зума и склеиваем с матрицей вида в итоговую матрицу для шейдера
        glm::mat4 zoomedProjection = glm::scale(m_Projection, glm::vec3(m_Zoom, m_Zoom, 1.0f));

        m_ViewProjection = zoomedProjection * m_View;
    }

}
