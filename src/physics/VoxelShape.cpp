#include "physics/VoxelShape.hpp"
#include <algorithm>
#include <limits>
#include <cmath>

namespace nve {

namespace physics {

// ============================================
// 构造函数实现
// ============================================

VoxelShape::VoxelShape() noexcept
    : m_isBoundingBoxValid(false) {
}

VoxelShape::VoxelShape(const DiscreteVoxelShape& shape) noexcept
    : m_shape(shape)
    , m_isBoundingBoxValid(false) {
}

VoxelShape::VoxelShape(const AABB& aabb) noexcept
    : m_shape(aabb)
    , m_isBoundingBoxValid(false) {
}

VoxelShape::VoxelShape(const std::vector<AABB>& aabbs) noexcept
    : m_isBoundingBoxValid(false) {
    // 将每个 AABB 转换为体素并合并
    for (const auto& aabb : aabbs) {
        m_shape.mergeInPlace(DiscreteVoxelShape(aabb));
    }
}

// ============================================
// 访问器方法实现
// ============================================

const DiscreteVoxelShape& VoxelShape::getDiscreteShape() const noexcept {
    return m_shape;
}

const std::vector<AABB>& VoxelShape::getAABBs() const noexcept {
    // 确保形状已优化
    const_cast<VoxelShape*>(this)->optimize();
    return m_shape.getMergedAABBs();
}

std::vector<AABB> VoxelShape::getTransformedAABBs() const noexcept {
    // 确保形状已优化
    const_cast<VoxelShape*>(this)->optimize();
    return m_shape.getTransformedAABBs();
}

const AABB& VoxelShape::getBoundingBox() const noexcept {
    if (!m_isBoundingBoxValid) {
        const_cast<VoxelShape*>(this)->updateBoundingBox();
    }
    return m_boundingBox;
}

void VoxelShape::setOffset(const glm::vec3& offset) noexcept {
    m_shape.setOffset(offset);
    m_isBoundingBoxValid = false;
}

const glm::vec3& VoxelShape::getOffset() const noexcept {
    return m_shape.getOffset();
}

// ============================================
// 形状操作实现
// ============================================

VoxelShape VoxelShape::merge(const VoxelShape& other) const noexcept {
    VoxelShape result;
    result.m_shape = m_shape.merge(other.m_shape);
    result.m_isBoundingBoxValid = false;
    return result;
}

VoxelShape VoxelShape::intersect(const VoxelShape& other) const noexcept {
    VoxelShape result;
    result.m_shape = m_shape.intersect(other.m_shape);
    result.m_isBoundingBoxValid = false;
    return result;
}

VoxelShape VoxelShape::subtract(const VoxelShape& other) const noexcept {
    VoxelShape result;
    result.m_shape = m_shape.subtract(other.m_shape);
    result.m_isBoundingBoxValid = false;
    return result;
}

void VoxelShape::mergeInPlace(const VoxelShape& other) noexcept {
    m_shape.mergeInPlace(other.m_shape);
    m_isBoundingBoxValid = false;
}

void VoxelShape::intersectInPlace(const VoxelShape& other) noexcept {
    m_shape.intersectInPlace(other.m_shape);
    m_isBoundingBoxValid = false;
}

void VoxelShape::subtractInPlace(const VoxelShape& other) noexcept {
    m_shape.subtractInPlace(other.m_shape);
    m_isBoundingBoxValid = false;
}

VoxelShape VoxelShape::move(const glm::vec3& delta) const noexcept {
    VoxelShape result(*this);
    result.moveInPlace(delta);
    return result;
}

void VoxelShape::moveInPlace(const glm::vec3& delta) noexcept {
    m_shape.setOffset(m_shape.getOffset() + delta);
    m_isBoundingBoxValid = false;
}

// ============================================
// 碰撞检测方法实现
// ============================================

bool VoxelShape::intersects(const AABB& aabb) const noexcept {
    return m_shape.intersects(aabb);
}

bool VoxelShape::intersects(const VoxelShape& other) const noexcept {
    // 首先检查包围盒
    if (!getBoundingBox().intersects(other.getBoundingBox())) {
        return false;
    }

    // 检查各个 AABB 的相交
    const auto& ourAABBs = getAABBs();
    const auto& theirAABBs = other.getAABBs();

    for (const auto& ourAABB : ourAABBs) {
        AABB ourTransformed = ourAABB.move(m_shape.getOffset());
        for (const auto& theirAABB : theirAABBs) {
            AABB theirTransformed = theirAABB.move(other.m_shape.getOffset());
            if (ourTransformed.intersects(theirTransformed)) {
                return true;
            }
        }
    }

    return false;
}

bool VoxelShape::contains(const glm::vec3& point) const noexcept {
    return m_shape.contains(point);
}

std::optional<VoxelShape::RayHit> VoxelShape::rayIntersect(
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance
) const noexcept {
    // optimize(); // 暂时注释掉，因为在 const 函数中调用

    std::optional<AABB::RayHit> closestHit;
    float closestT = std::numeric_limits<float>::infinity();

    // 检查与每个 AABB 的相交
    for (const auto& aabb : getAABBs()) {
        AABB transformed = aabb.move(m_shape.getOffset());
        auto hit = transformed.rayIntersect(origin, direction, maxDistance);
        if (hit && hit->tNear < closestT && hit->tNear >= 0.0f) {
            closestT = hit->tNear;
            closestHit = hit;
        }
    }

    if (closestHit) {
        return RayHit{
            closestHit->tNear,
            closestHit->tFar,
            closestHit->normal,
            glm::ivec3(0) // 暂时不提供体素位置
        };
    }

    return std::nullopt;
}

VoxelShape::CollisionResult VoxelShape::collideMoving(
    const AABB& aabb,
    const glm::vec3& movement
) const noexcept {
    CollisionResult result;
    result.collided = false;
    result.correction = glm::vec3(0.0f);
    result.penetrationDepth = 0.0f;
    result.normal = glm::vec3(0.0f);

    // 获取所有可能碰撞的 AABB
    // optimize(); // 暂时注释掉，因为在 const 函数中调用
    std::vector<AABB> colliders;

    for (const auto& shapeAABB : getAABBs()) {
        AABB transformed = shapeAABB.move(m_shape.getOffset());
        // 扩展碰撞器以包含移动路径
        AABB expandedAABB = transformed;
        if (movement.x > 0) {
            expandedAABB = AABB(
                expandedAABB.getMin(),
                expandedAABB.getMax() + glm::vec3(movement.x, 0.0f, 0.0f)
            );
        } else if (movement.x < 0) {
            expandedAABB = AABB(
                expandedAABB.getMin() + glm::vec3(movement.x, 0.0f, 0.0f),
                expandedAABB.getMax()
            );
        }
        // 对 Y 和 Z 做同样处理...

        // 检查是否有可能相交
        AABB expandedMoving = aabb.expand(std::abs(movement.x), std::abs(movement.y), std::abs(movement.z));
        if (expandedMoving.intersects(transformed)) {
            colliders.push_back(transformed);
        }
    }

    if (colliders.empty()) {
        return result;
    }

    glm::vec3 remainingMovement = movement;
    glm::vec3 totalCorrection(0.0f);

    // 按 Y、X、Z 顺序执行分轴碰撞解决
    int axisOrder[] = { 1, 0, 2 }; // Y, X, Z

    for (int axis : axisOrder) {
        float axisMovement = remainingMovement[axis];
        if (std::abs(axisMovement) < 0.0001f) {
            continue;
        }

        glm::vec3 correction(0.0f);
        float actualMovement = collideOnAxis(aabb.move(totalCorrection), colliders, axis, axisMovement, correction);

        totalCorrection += correction;
        remainingMovement[axis] -= actualMovement;
    }

    // 计算最终结果
    if (totalCorrection != glm::vec3(0.0f)) {
        result.collided = true;
        result.correction = totalCorrection;
        result.penetrationDepth = glm::length(totalCorrection);

        // 计算法向量
        if (std::abs(totalCorrection.y) > std::abs(totalCorrection.x) &&
            std::abs(totalCorrection.y) > std::abs(totalCorrection.z)) {
            result.normal = glm::vec3(0.0f, totalCorrection.y > 0 ? 1.0f : -1.0f, 0.0f);
        } else if (std::abs(totalCorrection.x) > std::abs(totalCorrection.z)) {
            result.normal = glm::vec3(totalCorrection.x > 0 ? 1.0f : -1.0f, 0.0f, 0.0f);
        } else {
            result.normal = glm::vec3(0.0f, 0.0f, totalCorrection.z > 0 ? 1.0f : -1.0f);
        }
    }

    return result;
}

// ============================================
// 辅助方法实现
// ============================================

bool VoxelShape::isEmpty() const noexcept {
    return m_shape.isEmpty();
}

void VoxelShape::optimize() noexcept {
    m_shape.optimize();
}

void VoxelShape::invalidateBoundingBox() noexcept {
    m_isBoundingBoxValid = false;
}

// ============================================
// 静态工厂方法实现
// ============================================

VoxelShape VoxelShape::block() noexcept {
    return VoxelShape(AABB(glm::vec3(0.0f), glm::vec3(1.0f)));
}

VoxelShape VoxelShape::slab(bool upper) noexcept {
    return VoxelShape(DiscreteVoxelShape::slab(upper));
}

VoxelShape VoxelShape::stairs(int facing, bool upsideDown) noexcept {
    return VoxelShape(DiscreteVoxelShape::stairs(facing, upsideDown));
}

VoxelShape VoxelShape::fence(bool north, bool south, bool east, bool west) noexcept {
    return VoxelShape(DiscreteVoxelShape::fence(north, south, east, west));
}

VoxelShape VoxelShape::door(bool isOpen, int facing, bool isRight) noexcept {
    (void)facing; (void)isRight;
    // 简单的门形状实现
    if (isOpen) {
        // 门打开时只有门框的一部分
        return VoxelShape();
    } else {
        // 门关闭时是一个完整的方块
        return block();
    }
}

// ============================================
// 私有方法实现
// ============================================

void VoxelShape::updateBoundingBox() noexcept {
    m_boundingBox = m_shape.getBoundingBox();
    m_isBoundingBoxValid = true;
}

float VoxelShape::collideOnAxis(
    const AABB& movingAABB,
    const std::vector<AABB>& colliders,
    int axis,
    float movement,
    glm::vec3& correction
) noexcept {
    float closestHit = movement;
    float sign = movement > 0.0f ? 1.0f : -1.0f;

    // 对于每个碰撞体，计算在该轴上的碰撞
    for (const auto& collider : colliders) {
        // 首先检查在其他轴上是否有重叠
        bool overlaps = true;
        for (int otherAxis = 0; otherAxis < 3; ++otherAxis) {
            if (otherAxis == axis) continue;
            float movingMin = movingAABB.getMin()[otherAxis];
            float movingMax = movingAABB.getMax()[otherAxis];
            float colliderMin = collider.getMin()[otherAxis];
            float colliderMax = collider.getMax()[otherAxis];

            if (movingMax <= colliderMin || movingMin >= colliderMax) {
                overlaps = false;
                break;
            }
        }

        if (!overlaps) {
            continue;
        }

        // 计算在该轴上的碰撞距离
        float movingMin = movingAABB.getMin()[axis];
        float movingMax = movingAABB.getMax()[axis];
        float colliderMin = collider.getMin()[axis];
        float colliderMax = collider.getMax()[axis];

        float hitDistance;
        if (sign > 0.0f) {
            // 向右移动，碰撞左边界
            hitDistance = colliderMin - movingMax;
        } else {
            // 向左移动，碰撞右边界
            hitDistance = colliderMax - movingMin;
        }

        // 检查是否会发生碰撞（比当前最近的碰撞更近）
        if ((sign > 0.0f && hitDistance <= closestHit && hitDistance >= 0.0f) ||
            (sign < 0.0f && hitDistance >= closestHit && hitDistance <= 0.0f)) {
            // 发生碰撞，更新最近的碰撞距离
            closestHit = hitDistance;
        }
    }

    // 计算校正量
    if (closestHit != movement) {
        correction[axis] = closestHit - movement;
        return closestHit - 0.0001f * sign; // 稍微偏移避免浮点精度问题
    }

    return movement;
}

} // namespace physics
} // namespace nve
