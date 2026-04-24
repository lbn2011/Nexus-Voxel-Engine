#pragma once

#include "physics/AABB.hpp"
#include "physics/DiscreteVoxelShape.hpp"
#include <vector>
#include <memory>
#include <optional>
#include <glm/glm.hpp>

namespace nve {

namespace physics {

/**
 * @brief 体素形状基类
 * 
 * 用于表示复杂的碰撞形状，支持多种实现方式。
 * 提供统一的接口用于碰撞检测和形状操作。
 */
class VoxelShape {
public:
    /**
     * @brief 射线与 VoxelShape 的相交检测结果
     */
    struct RayHit {
        float tNear;       // 进入点的 t 值
        float tFar;        // 离开点的 t 值
        glm::vec3 normal;  // 相交面的法向量
        glm::ivec3 voxelPos; // 相交的体素位置（如果适用）
    };

    /**
     * @brief 碰撞结果信息
     */
    struct CollisionResult {
        bool collided;           // 是否碰撞
        glm::vec3 correction;    // 校正向量（推回非碰撞位置）
        float penetrationDepth;  // 穿透深度
        glm::vec3 normal;        // 碰撞法向量
    };

protected:
    DiscreteVoxelShape m_shape;   // 离散体素形状
    AABB m_boundingBox;          // 包围盒
    bool m_isBoundingBoxValid;   // 包围盒是否有效

public:
    // ============================================
    // 构造函数
    // ============================================

    /**
     * @brief 默认构造函数，创建一个空的形状
     */
    VoxelShape() noexcept;

    /**
     * @brief 从离散体素形状构造
     */
    explicit VoxelShape(const DiscreteVoxelShape& shape) noexcept;

    /**
     * @brief 从单个 AABB 构造
     */
    explicit VoxelShape(const AABB& aabb) noexcept;

    /**
     * @brief 从多个 AABB 构造
     */
    explicit VoxelShape(const std::vector<AABB>& aabbs) noexcept;

    /**
     * @brief 拷贝构造函数
     */
    VoxelShape(const VoxelShape& other) noexcept = default;

    /**
     * @brief 移动构造函数
     */
    VoxelShape(VoxelShape&& other) noexcept = default;

    // ============================================
    // 赋值运算符
    // ============================================

    VoxelShape& operator=(const VoxelShape& other) noexcept = default;
    VoxelShape& operator=(VoxelShape&& other) noexcept = default;

    // ============================================
    // 访问器方法
    // ============================================

    /**
     * @brief 获取离散体素形状
     */
    [[nodiscard]] const DiscreteVoxelShape& getDiscreteShape() const noexcept;

    /**
     * @brief 获取合并后的 AABB 列表
     */
    [[nodiscard]] const std::vector<AABB>& getAABBs() const noexcept;

    /**
     * @brief 获取应用了偏移的合并 AABB 列表
     */
    [[nodiscard]] std::vector<AABB> getTransformedAABBs() const noexcept;

    /**
     * @brief 获取包围盒
     */
    [[nodiscard]] const AABB& getBoundingBox() const noexcept;

    /**
     * @brief 设置偏移量
     */
    void setOffset(const glm::vec3& offset) noexcept;

    /**
     * @brief 获取偏移量
     */
    [[nodiscard]] const glm::vec3& getOffset() const noexcept;

    // ============================================
    // 形状操作
    // ============================================

    /**
     * @brief 与另一个形状合并
     */
    [[nodiscard]] VoxelShape merge(const VoxelShape& other) const noexcept;

    /**
     * @brief 计算与另一个形状的交集
     */
    [[nodiscard]] VoxelShape intersect(const VoxelShape& other) const noexcept;

    /**
     * @brief 计算与另一个形状的差集
     */
    [[nodiscard]] VoxelShape subtract(const VoxelShape& other) const noexcept;

    /**
     * @brief 原地与另一个形状合并
     */
    void mergeInPlace(const VoxelShape& other) noexcept;

    /**
     * @brief 原地计算与另一个形状的交集
     */
    void intersectInPlace(const VoxelShape& other) noexcept;

    /**
     * @brief 原地计算与另一个形状的差集
     */
    void subtractInPlace(const VoxelShape& other) noexcept;

    /**
     * @brief 移动形状
     */
    [[nodiscard]] VoxelShape move(const glm::vec3& delta) const noexcept;

    /**
     * @brief 原地移动形状
     */
    void moveInPlace(const glm::vec3& delta) noexcept;

    // ============================================
    // 碰撞检测方法
    // ============================================

    /**
     * @brief 检测与 AABB 的相交
     */
    [[nodiscard]] bool intersects(const AABB& aabb) const noexcept;

    /**
     * @brief 检测与另一个 VoxelShape 的相交
     */
    [[nodiscard]] bool intersects(const VoxelShape& other) const noexcept;

    /**
     * @brief 检测点是否在形状内部
     */
    [[nodiscard]] bool contains(const glm::vec3& point) const noexcept;

    /**
     * @brief 射线与形状的相交检测
     */
    [[nodiscard]] std::optional<RayHit> rayIntersect(
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance = std::numeric_limits<float>::infinity()
    ) const noexcept;

    /**
     * @brief 计算移动时的碰撞（分轴碰撞解决）
     * @param aabb 要移动的 AABB
     * @param movement 移动向量
     * @return 碰撞结果
     */
    [[nodiscard]] CollisionResult collideMoving(
        const AABB& aabb,
        const glm::vec3& movement
    ) const noexcept;

    // ============================================
    // 辅助方法
    // ============================================

    /**
     * @brief 检查是否为空
     */
    [[nodiscard]] bool isEmpty() const noexcept;

    /**
     * @brief 优化形状
     */
    void optimize() noexcept;

    /**
     * @brief 使包围盒失效（需要重新计算）
     */
    void invalidateBoundingBox() noexcept;

    // ============================================
    // 静态工厂方法
    // ============================================

    /**
     * @brief 创建一个完整的方块形状
     */
    [[nodiscard]] static VoxelShape block() noexcept;

    /**
     * @brief 创建一个台阶形状
     */
    [[nodiscard]] static VoxelShape slab(bool upper = false) noexcept;

    /**
     * @brief 创建一个楼梯形状
     */
    [[nodiscard]] static VoxelShape stairs(int facing = 0, bool upsideDown = false) noexcept;

    /**
     * @brief 创建一个栅栏形状
     */
    [[nodiscard]] static VoxelShape fence(bool north = false, bool south = false, bool east = false, bool west = false) noexcept;

    /**
     * @brief 创建一个门形状
     */
    [[nodiscard]] static VoxelShape door(bool isOpen = false, int facing = 0, bool isRight = false) noexcept;

private:
    /**
     * @brief 更新包围盒
     */
    void updateBoundingBox() noexcept;

    /**
     * @brief 在单个轴上执行碰撞检测
     */
    static float collideOnAxis(
        const AABB& movingAABB,
        const std::vector<AABB>& colliders,
        int axis,
        float movement,
        glm::vec3& correction
    ) noexcept;
};

} // namespace physics
} // namespace nve
