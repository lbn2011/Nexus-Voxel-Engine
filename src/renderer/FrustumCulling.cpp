#include "renderer/FrustumCulling.hpp"
#include "core/LogManager.hpp"

namespace nve::renderer {

/**
 * @brief 更新视锥体
 * @param viewProjection 视图投影矩阵
 */
void Frustum::update(const glm::mat4& viewProjection) {
    glm::mat4 matrix = glm::transpose(viewProjection);
    
    m_planes[LEFT].normal.x = matrix[0][3] + matrix[0][0];
    m_planes[LEFT].normal.y = matrix[1][3] + matrix[1][0];
    m_planes[LEFT].normal.z = matrix[2][3] + matrix[2][0];
    m_planes[LEFT].distance = matrix[3][3] + matrix[3][0];
    
    m_planes[RIGHT].normal.x = matrix[0][3] - matrix[0][0];
    m_planes[RIGHT].normal.y = matrix[1][3] - matrix[1][0];
    m_planes[RIGHT].normal.z = matrix[2][3] - matrix[2][0];
    m_planes[RIGHT].distance = matrix[3][3] - matrix[3][0];
    
    m_planes[BOTTOM].normal.x = matrix[0][3] + matrix[0][1];
    m_planes[BOTTOM].normal.y = matrix[1][3] + matrix[1][1];
    m_planes[BOTTOM].normal.z = matrix[2][3] + matrix[2][1];
    m_planes[BOTTOM].distance = matrix[3][3] + matrix[3][1];
    
    m_planes[TOP].normal.x = matrix[0][3] - matrix[0][1];
    m_planes[TOP].normal.y = matrix[1][3] - matrix[1][1];
    m_planes[TOP].normal.z = matrix[2][3] - matrix[2][1];
    m_planes[TOP].distance = matrix[3][3] - matrix[3][1];
    
    m_planes[NEAR].normal.x = matrix[0][3] + matrix[0][2];
    m_planes[NEAR].normal.y = matrix[1][3] + matrix[1][2];
    m_planes[NEAR].normal.z = matrix[2][3] + matrix[2][2];
    m_planes[NEAR].distance = matrix[3][3] + matrix[3][2];
    
    m_planes[FAR].normal.x = matrix[0][3] - matrix[0][2];
    m_planes[FAR].normal.y = matrix[1][3] - matrix[1][2];
    m_planes[FAR].normal.z = matrix[2][3] - matrix[2][2];
    m_planes[FAR].distance = matrix[3][3] - matrix[3][2];
    
    for (int i = 0; i < 6; i++) {
        m_planes[i].normalize();
    }
}

/**
 * @brief 检查 AABB 是否在视锥体内
 * @param box AABB 包围盒
 * @return 是否可见
 */
bool Frustum::isBoxVisible(const AABB& box) const {
    return isBoxVisible(box.min, box.max);
}

/**
 * @brief 检查最小最大点是否在视锥体内
 * @param min 最小点
 * @param max 最大点
 * @return 是否可见
 */
bool Frustum::isBoxVisible(const glm::vec3& min, const glm::vec3& max) const {
    for (int i = 0; i < 6; i++) {
        glm::vec3 positiveVertex = min;
        
        if (m_planes[i].normal.x >= 0.0f) positiveVertex.x = max.x;
        if (m_planes[i].normal.y >= 0.0f) positiveVertex.y = max.y;
        if (m_planes[i].normal.z >= 0.0f) positiveVertex.z = max.z;
        
        float distance = m_planes[i].getSignedDistanceToPoint(positiveVertex);
        
        if (distance < 0.0f) {
            return false;
        }
    }
    return true;
}

/**
 * @brief 检查点是否在视锥体内
 * @param point 点坐标
 * @return 是否可见
 */
bool Frustum::isPointVisible(const glm::vec3& point) const {
    for (int i = 0; i < 6; i++) {
        float distance = m_planes[i].getSignedDistanceToPoint(point);
        if (distance < 0.0f) {
            return false;
        }
    }
    return true;
}

} // namespace nve::renderer
