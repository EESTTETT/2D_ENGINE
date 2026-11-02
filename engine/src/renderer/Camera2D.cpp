#include "engine/renderer/Camera2D.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace Engine {

    Camera2D::Camera2D(float left, float right, float bottom, float top)
        : m_Projection(glm::ortho(left, right, bottom, top, -1.0f, 1.0f))
    {
        m_ViewProjection = m_Projection * m_View;
    }

    void Camera2D::SetProjection(float left, float right, float bottom, float top) {
        m_Projection     = glm::ortho(left, right, bottom, top, -1.0f, 1.0f);
        m_ViewProjection = m_Projection * m_View;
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
        // Build a transform that moves and rotates the camera
        glm::mat4 transform = glm::translate(glm::mat4(1.0f), m_Position)
                             * glm::rotate(glm::mat4(1.0f),
                                           glm::radians(m_Rotation),
                                           glm::vec3(0, 0, 1));

        // The view matrix is the inverse of the camera's transform
        m_View = glm::inverse(transform);

        // Apply zoom by scaling projection
        glm::mat4 zoomedProjection = glm::scale(m_Projection, glm::vec3(m_Zoom, m_Zoom, 1.0f));

        m_ViewProjection = zoomedProjection * m_View;
    }

} // namespace Engine
