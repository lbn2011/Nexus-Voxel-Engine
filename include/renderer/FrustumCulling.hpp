#pragma once

#include "core/Types.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace nve::renderer {

struct AABB {
    glm::vec3 min;
    glm::vec3 max;

    AABB() = default;
    AABB(const glm::vec3& minPoint, const glm::vec3& maxPoint)
        : min(minPoint), max(maxPoint) {}

    [[nodiscard]] glm::vec3 getCenter() const { return (min + max) * 0.5f; }
    [[nodiscard]] glm::vec3 getSize() const { return max - min; }
};

struct Plane {
    glm::vec3 normal;
    float distance;

    Plane() = default;
    Plane(const glm::vec3& norm, float dist) : normal(norm), distance(dist) {}

    void normalize() {
        float length = glm::length(normal);
        normal /= length;
        distance /= length;
    }

    [[nodiscard]] float getSignedDistanceToPoint(const glm::vec3& point) const {
        return glm::dot(normal, point) + distance;
    }
};

class Frustum {
public:
    Frustum() = default;
    ~Frustum() = default;

    void update(const glm::mat4& viewProjection);
    
    [[nodiscard]] bool isBoxVisible(const AABB& box) const;
    [[nodiscard]] bool isBoxVisible(const glm::vec3& min, const glm::vec3& max) const;
    [[nodiscard]] bool isPointVisible(const glm::vec3& point) const;

private:
    enum { LEFT = 0, RIGHT = 1, TOP = 2, BOTTOM = 3, NEAR = 4, FAR = 5 };
    Plane m_planes[6];
};

} // namespace nve::renderer
