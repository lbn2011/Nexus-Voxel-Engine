#include "physics/AABB.hpp"
#include <glm/gtx/norm.hpp>
#include <algorithm>
#include <limits>

namespace nve {

namespace physics {

// ============================================
// 构造函数实现
// ============================================

AABB::AABB() noexcept
    : m_min(std::numeric_limits<float>::infinity())
    , m_max(-std::numeric_limits<float>::infinity()) {
}

AABB::AABB(const glm::vec3& min, const glm::vec3& max) noexcept
    : m_min(min)
    , m_max(max) {
}

AABB::AABB(const glm::vec3& center, float halfExtent) noexcept
    : m_min(center - glm::vec3(halfExtent))
    , m_max(center + glm::vec3(halfExtent)) {
}

AABB AABB::fromCenterAndHalfExtents(const glm::vec3& center, const glm::vec3& halfExtents) noexcept {
    AABB aabb;
    aabb.m_min = center - halfExtents;
    aabb.m_max = center + halfExtents;
    return aabb;
}

// ============================================
// 访问器方法实现
// ============================================

const glm::vec3& AABB::getMin() const noexcept {
    return m_min;
}

const glm::vec3& AABB::getMax() const noexcept {
    return m_max;
}

void AABB::setMin(const glm::vec3& min) noexcept {
    m_min = min;
}

void AABB::setMax(const glm::vec3& max) noexcept {
    m_max = max;
}

glm::vec3 AABB::getCenter() const noexcept {
    return (m_min + m_max) * 0.5f;
}

glm::vec3 AABB::getSize() const noexcept {
    return m_max - m_min;
}

glm::vec3 AABB::getHalfExtents() const noexcept {
    return getSize() * 0.5f;
}

float AABB::getVolume() const noexcept {
    const glm::vec3 size = getSize();
    return size.x * size.y * size.z;
}

float AABB::getSurfaceArea() const noexcept {
    const glm::vec3 size = getSize();
    return 2.0f * (size.x * size.y + size.x * size.z + size.y * size.z);
}

// ============================================
// 几何操作方法实现
// ============================================

AABB AABB::move(const glm::vec3& delta) const noexcept {
    return AABB(m_min + delta, m_max + delta);
}

void AABB::moveInPlace(const glm::vec3& delta) noexcept {
    m_min += delta;
    m_max += delta;
}

AABB AABB::expand(float amount) const noexcept {
    return expand(amount, amount, amount);
}

AABB AABB::expand(float x, float y, float z) const noexcept {
    return AABB(
        m_min - glm::vec3(x, y, z),
        m_max + glm::vec3(x, y, z)
    );
}

AABB AABB::expand(const glm::vec3& amount) const noexcept {
    return expand(amount.x, amount.y, amount.z);
}

AABB AABB::expandTowards(const glm::vec3& direction, float amount) const noexcept {
    glm::vec3 newMin = m_min;
    glm::vec3 newMax = m_max;

    // 计算方向向量的符号，确定向哪个方向扩展
    if (direction.x < 0.0f) {
        newMin.x -= amount;
    } else if (direction.x > 0.0f) {
        newMax.x += amount;
    }

    if (direction.y < 0.0f) {
        newMin.y -= amount;
    } else if (direction.y > 0.0f) {
        newMax.y += amount;
    }

    if (direction.z < 0.0f) {
        newMin.z -= amount;
    } else if (direction.z > 0.0f) {
        newMax.z += amount;
    }

    return AABB(newMin, newMax);
}

void AABB::expandInPlace(float amount) noexcept {
    m_min -= glm::vec3(amount);
    m_max += glm::vec3(amount);
}

AABB AABB::scale(float scale) const noexcept {
    const glm::vec3 center = getCenter();
    const glm::vec3 halfExtents = getHalfExtents() * scale;
    return AABB(center, halfExtents);
}

AABB AABB::scale(const glm::vec3& scale) const noexcept {
    const glm::vec3 center = getCenter();
    const glm::vec3 halfExtents = getHalfExtents() * scale;
    return AABB(center, halfExtents);
}

// ============================================
// 碰撞检测方法实现
// ============================================

bool AABB::intersects(const AABB& other) const noexcept {
    // 使用分离轴定理（SAT）进行 AABB 相交检测
    return (m_min.x <= other.m_max.x && m_max.x >= other.m_min.x) &&
           (m_min.y <= other.m_max.y && m_max.y >= other.m_min.y) &&
           (m_min.z <= other.m_max.z && m_max.z >= other.m_min.z);
}

bool AABB::contains(const glm::vec3& point) const noexcept {
    return (point.x >= m_min.x && point.x <= m_max.x) &&
           (point.y >= m_min.y && point.y <= m_max.y) &&
           (point.z >= m_min.z && point.z <= m_max.z);
}

bool AABB::contains(const AABB& other) const noexcept {
    return (other.m_min.x >= m_min.x && other.m_max.x <= m_max.x) &&
           (other.m_min.y >= m_min.y && other.m_max.y <= m_max.y) &&
           (other.m_min.z >= m_min.z && other.m_max.z <= m_max.z);
}

AABB AABB::intersection(const AABB& other) const noexcept {
    if (!intersects(other)) {
        return AABB();
    }

    return AABB(
        glm::vec3(
            std::max(m_min.x, other.m_min.x),
            std::max(m_min.y, other.m_min.y),
            std::max(m_min.z, other.m_min.z)
        ),
        glm::vec3(
            std::min(m_max.x, other.m_max.x),
            std::min(m_max.y, other.m_max.y),
            std::min(m_max.z, other.m_max.z)
        )
    );
}

AABB AABB::merge(const AABB& other) const noexcept {
    return AABB(
        glm::vec3(
            std::min(m_min.x, other.m_min.x),
            std::min(m_min.y, other.m_min.y),
            std::min(m_min.z, other.m_min.z)
        ),
        glm::vec3(
            std::max(m_max.x, other.m_max.x),
            std::max(m_max.y, other.m_max.y),
            std::max(m_max.z, other.m_max.z)
        )
    );
}

AABB AABB::merge(const glm::vec3& point) const noexcept {
    return AABB(
        glm::vec3(
            std::min(m_min.x, point.x),
            std::min(m_min.y, point.y),
            std::min(m_min.z, point.z)
        ),
        glm::vec3(
            std::max(m_max.x, point.x),
            std::max(m_max.y, point.y),
            std::max(m_max.z, point.z)
        )
    );
}

// ============================================
// 射线相交检测实现
// ============================================

std::optional<AABB::RayHit> AABB::rayIntersect(
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance
) const noexcept {
    // 使用 Slab 算法进行射线-AABB 相交检测
    float tMin = -std::numeric_limits<float>::infinity();
    float tMax = std::numeric_limits<float>::infinity();
    int hitAxis = -1;
    float hitSign = 1.0f;

    // 对 X、Y、Z 三个轴分别计算
    for (int i = 0; i < 3; ++i) {
        if (std::abs(direction[i]) > std::numeric_limits<float>::epsilon()) {
            float invD = 1.0f / direction[i];
            float t0 = (m_min[i] - origin[i]) * invD;
            float t1 = (m_max[i] - origin[i]) * invD;

            // 确保 t0 <= t1
            if (t0 > t1) {
                std::swap(t0, t1);
            }

            // 更新 tMin 和 tMax
            if (t0 > tMin) {
                tMin = t0;
                hitAxis = i;
                hitSign = (direction[i] < 0.0f) ? 1.0f : -1.0f;
            }
            tMax = std::min(tMax, t1);

            // 提前退出：如果 tMin > tMax，说明不相交
            if (tMin > tMax) {
                return std::nullopt;
            }
        } else {
            // 射线与该轴平行，检查原点是否在该轴的范围内
            if (origin[i] < m_min[i] || origin[i] > m_max[i]) {
                return std::nullopt;
            }
        }
    }

    // 检查相交是否在有效距离范围内
    if (tMax < 0.0f || tMin > maxDistance) {
        return std::nullopt;
    }

    // 计算法向量
    glm::vec3 normal(0.0f);
    if (hitAxis >= 0) {
        normal[hitAxis] = hitSign;
    }

    return RayHit{ tMin, tMax, normal };
}

// ============================================
// 距离计算方法实现
// ============================================

float AABB::distanceTo(const glm::vec3& point) const noexcept {
    return glm::sqrt(distanceSquaredTo(point));
}

float AABB::distanceTo(const AABB& other) const noexcept {
    return glm::sqrt(distanceSquaredTo(other));
}

float AABB::distanceSquaredTo(const glm::vec3& point) const noexcept {
    float sqDist = 0.0f;

    // 对每个轴计算距离平方
    for (int i = 0; i < 3; ++i) {
        if (point[i] < m_min[i]) {
            float diff = m_min[i] - point[i];
            sqDist += diff * diff;
        } else if (point[i] > m_max[i]) {
            float diff = point[i] - m_max[i];
            sqDist += diff * diff;
        }
        // 否则该轴距离为 0，不增加 sqDist
    }

    return sqDist;
}

float AABB::distanceSquaredTo(const AABB& other) const noexcept {
    float sqDist = 0.0f;

    // 对每个轴计算距离平方
    for (int i = 0; i < 3; ++i) {
        if (m_max[i] < other.m_min[i]) {
            float diff = other.m_min[i] - m_max[i];
            sqDist += diff * diff;
        } else if (other.m_max[i] < m_min[i]) {
            float diff = m_min[i] - other.m_max[i];
            sqDist += diff * diff;
        }
        // 否则该轴有重叠，距离为 0
    }

    return sqDist;
}

// ============================================
// 辅助方法实现
// ============================================

bool AABB::isEmpty() const noexcept {
    return getVolume() <= 0.0f;
}

bool AABB::isValid() const noexcept {
    return m_min.x <= m_max.x && m_min.y <= m_max.y && m_min.z <= m_max.z;
}

void AABB::validate() noexcept {
    if (m_min.x > m_max.x) std::swap(m_min.x, m_max.x);
    if (m_min.y > m_max.y) std::swap(m_min.y, m_max.y);
    if (m_min.z > m_max.z) std::swap(m_min.z, m_max.z);
}

AABB AABB::getValidated() const noexcept {
    AABB result(*this);
    result.validate();
    return result;
}

std::array<glm::vec3, 8> AABB::getCorners() const noexcept {
    return {
        glm::vec3(m_min.x, m_min.y, m_min.z),
        glm::vec3(m_max.x, m_min.y, m_min.z),
        glm::vec3(m_min.x, m_max.y, m_min.z),
        glm::vec3(m_max.x, m_max.y, m_min.z),
        glm::vec3(m_min.x, m_min.y, m_max.z),
        glm::vec3(m_max.x, m_min.y, m_max.z),
        glm::vec3(m_min.x, m_max.y, m_max.z),
        glm::vec3(m_max.x, m_max.y, m_max.z)
    };
}

glm::vec3 AABB::closestPoint(const glm::vec3& point) const noexcept {
    glm::vec3 result;

    // 对每个轴将点限制在 AABB 范围内
    for (int i = 0; i < 3; ++i) {
        result[i] = std::max(m_min[i], std::min(point[i], m_max[i]));
    }

    return result;
}

// ============================================
// 运算符重载实现
// ============================================

bool AABB::operator==(const AABB& other) const noexcept {
    return m_min == other.m_min && m_max == other.m_max;
}

bool AABB::operator!=(const AABB& other) const noexcept {
    return !(*this == other);
}

} // namespace physics
} // namespace nve
