#pragma once

#include "core/Types.hpp"
#include <glm/glm.hpp>
#include <optional>

namespace nve {

namespace physics {

/**
 * @brief 轴对齐包围盒（Axis-Aligned Bounding Box）类
 * 
 * 用于表示 3D 空间中的一个轴对齐的矩形盒子，
 * 支持各种碰撞检测和几何操作。
 */
class AABB {
private:
    glm::vec3 m_min; // 包围盒的最小坐标点
    glm::vec3 m_max; // 包围盒的最大坐标点

public:
    // ============================================
    // 构造函数
    // ============================================

    /**
     * @brief 默认构造函数，创建一个空的 AABB
     */
    AABB() noexcept;

    /**
     * @brief 从最小和最大坐标点构造 AABB
     * @param min 最小坐标点
     * @param max 最大坐标点
     */
    AABB(const glm::vec3& min, const glm::vec3& max) noexcept;

    /**
     * @brief 从中心和半尺寸构造 AABB
     * @param center 中心点
     * @param halfExtents 半尺寸（从中心到边的距离）
     */
    AABB(const glm::vec3& center, float halfExtent) noexcept;

    /**
     * @brief 从中心和半尺寸构造 AABB（静态工厂函数
     * @param center 中心点
     * @param halfExtents 三维半尺寸
     */
    static AABB fromCenterAndHalfExtents(const glm::vec3& center, const glm::vec3& halfExtents) noexcept;

    /**
     * @brief 拷贝构造函数
     */
    AABB(const AABB& other) noexcept = default;

    /**
     * @brief 移动构造函数
     */
    AABB(AABB&& other) noexcept = default;

    /**
     * @brief 拷贝赋值运算符
     */
    AABB& operator=(const AABB& other) noexcept = default;

    /**
     * @brief 移动赋值运算符
     */
    AABB& operator=(AABB&& other) noexcept = default;

    // ============================================
    // 访问器方法
    // ============================================

    /**
     * @brief 获取最小坐标点
     * @return 最小坐标点的引用
     */
    [[nodiscard]] const glm::vec3& getMin() const noexcept;

    /**
     * @brief 获取最大坐标点
     * @return 最大坐标点的引用
     */
    [[nodiscard]] const glm::vec3& getMax() const noexcept;

    /**
     * @brief 设置最小坐标点
     * @param min 新的最小坐标点
     */
    void setMin(const glm::vec3& min) noexcept;

    /**
     * @brief 设置最大坐标点
     * @param max 新的最大坐标点
     */
    void setMax(const glm::vec3& max) noexcept;

    /**
     * @brief 获取中心点
     * @return 包围盒的中心点
     */
    [[nodiscard]] glm::vec3 getCenter() const noexcept;

    /**
     * @brief 获取尺寸（从 min 到 max 的向量）
     * @return 包围盒的尺寸
     */
    [[nodiscard]] glm::vec3 getSize() const noexcept;

    /**
     * @brief 获取半尺寸
     * @return 包围盒的半尺寸
     */
    [[nodiscard]] glm::vec3 getHalfExtents() const noexcept;

    /**
     * @brief 获取体积
     * @return 包围盒的体积
     */
    [[nodiscard]] float getVolume() const noexcept;

    /**
     * @brief 获取表面积
     * @return 包围盒的表面积
     */
    [[nodiscard]] float getSurfaceArea() const noexcept;

    // ============================================
    // 几何操作方法
    // ============================================

    /**
     * @brief 移动 AABB
     * @param delta 移动的向量
     * @return 移动后的新 AABB
     */
    [[nodiscard]] AABB move(const glm::vec3& delta) const noexcept;

    /**
     * @brief 原地移动 AABB
     * @param delta 移动的向量
     */
    void moveInPlace(const glm::vec3& delta) noexcept;

    /**
     * @brief 向各个方向均匀膨胀 AABB
     * @param amount 膨胀的量（正数）
     * @return 膨胀后的新 AABB
     */
    [[nodiscard]] AABB expand(float amount) const noexcept;

    /**
     * @brief 向各个方向分别膨胀 AABB
     * @param x X 方向膨胀量
     * @param y Y 方向膨胀量
     * @param z Z 方向膨胀量
     * @return 膨胀后的新 AABB
     */
    [[nodiscard]] AABB expand(float x, float y, float z) const noexcept;

    /**
     * @brief 向各个方向分别膨胀 AABB
     * @param amount 各方向的膨胀量
     * @return 膨胀后的新 AABB
     */
    [[nodiscard]] AABB expand(const glm::vec3& amount) const noexcept;

    /**
     * @brief 向指定方向膨胀 AABB
     * @param direction 膨胀的方向（单位向量）
     * @param amount 膨胀的量
     * @return 膨胀后的新 AABB
     */
    [[nodiscard]] AABB expandTowards(const glm::vec3& direction, float amount) const noexcept;

    /**
     * @brief 原地向各个方向均匀膨胀 AABB
     * @param amount 膨胀的量
     */
    void expandInPlace(float amount) noexcept;

    /**
     * @brief 缩放 AABB（从中心点开始）
     * @param scale 缩放因子
     * @return 缩放后的新 AABB
     */
    [[nodiscard]] AABB scale(float scale) const noexcept;

    /**
     * @brief 三维缩放 AABB（从中心点开始）
     * @param scale 各轴的缩放因子
     * @return 缩放后的新 AABB
     */
    [[nodiscard]] AABB scale(const glm::vec3& scale) const noexcept;

    // ============================================
    // 碰撞检测方法
    // ============================================

    /**
     * @brief 检测是否与另一个 AABB 相交
     * @param other 另一个 AABB
     * @return 如果相交返回 true
     */
    [[nodiscard]] bool intersects(const AABB& other) const noexcept;

    /**
     * @brief 检测点是否在 AABB 内部
     * @param point 要检测的点
     * @return 如果点在内部返回 true
     */
    [[nodiscard]] bool contains(const glm::vec3& point) const noexcept;

    /**
     * @brief 检测另一个 AABB 是否完全在当前 AABB 内部
     * @param other 另一个 AABB
     * @return 如果完全包含返回 true
     */
    [[nodiscard]] bool contains(const AABB& other) const noexcept;

    /**
     * @brief 计算与另一个 AABB 的交集
     * @param other 另一个 AABB
     * @return 交集 AABB，如果不相交则返回空 AABB
     */
    [[nodiscard]] AABB intersection(const AABB& other) const noexcept;

    /**
     * @brief 计算与另一个 AABB 的合并（包含两者的最小 AABB）
     * @param other 另一个 AABB
     * @return 合并后的 AABB
     */
    [[nodiscard]] AABB merge(const AABB& other) const noexcept;

    /**
     * @brief 合并一个点到 AABB
     * @param point 要合并的点
     * @return 合并后的 AABB
     */
    [[nodiscard]] AABB merge(const glm::vec3& point) const noexcept;

    // ============================================
    // 射线相交检测
    // ============================================

    /**
     * @brief 射线相交检测结果
     */
    struct RayHit {
        float tNear;   // 进入点的 t 值
        float tFar;    // 离开点的 t 值
        glm::vec3 normal; // 相交面的法向量
    };

    /**
     * @brief 使用 Slab 算法检测射线与 AABB 的相交
     * @param origin 射线起点
     * @param direction 射线方向（应该是单位向量）
     * @param maxDistance 最大检测距离
     * @return 可选的相交结果，如果相交则包含 RayHit
     */
    [[nodiscard]] std::optional<RayHit> rayIntersect(
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance = std::numeric_limits<float>::infinity()
    ) const noexcept;

    // ============================================
    // 距离计算方法
    // ============================================

    /**
     * @brief 计算到点的最短距离（如果点在内部则为 0）
     * @param point 目标点
     * @return 最短距离
     */
    [[nodiscard]] float distanceTo(const glm::vec3& point) const noexcept;

    /**
     * @brief 计算到另一个 AABB 的最短距离（如果相交则为 0）
     * @param other 另一个 AABB
     * @return 最短距离
     */
    [[nodiscard]] float distanceTo(const AABB& other) const noexcept;

    /**
     * @brief 计算到点的最短距离的平方
     * @param point 目标点
     * @return 最短距离的平方
     */
    [[nodiscard]] float distanceSquaredTo(const glm::vec3& point) const noexcept;

    /**
     * @brief 计算到另一个 AABB 的最短距离的平方
     * @param other 另一个 AABB
     * @return 最短距离的平方
     */
    [[nodiscard]] float distanceSquaredTo(const AABB& other) const noexcept;

    // ============================================
    // 辅助方法
    // ============================================

    /**
     * @brief 检查 AABB 是否为空（体积 <= 0）
     * @return 如果为空返回 true
     */
    [[nodiscard]] bool isEmpty() const noexcept;

    /**
     * @brief 检查 AABB 是否有效（min <= max 在所有轴上）
     * @return 如果有效返回 true
     */
    [[nodiscard]] bool isValid() const noexcept;

    /**
     * @brief 使 AABB 有效（确保 min <= max）
     */
    void validate() noexcept;

    /**
     * @brief 获取一个有效的 AABB（确保 min <= max）
     * @return 有效的 AABB
     */
    [[nodiscard]] AABB getValidated() const noexcept;

    /**
     * @brief 获取 AABB 的 8 个顶点
     * @return 包含 8 个顶点的数组
     */
    [[nodiscard]] std::array<glm::vec3, 8> getCorners() const noexcept;

    /**
     * @brief 找到 AABB 上距离给定点最近的点
     * @param point 目标点
     * @return AABB 上最近的点
     */
    [[nodiscard]] glm::vec3 closestPoint(const glm::vec3& point) const noexcept;

    // ============================================
    // 运算符重载
    // ============================================

    /**
     * @brief 相等比较运算符
     */
    [[nodiscard]] bool operator==(const AABB& other) const noexcept;

    /**
     * @brief 不等比较运算符
     */
    [[nodiscard]] bool operator!=(const AABB& other) const noexcept;
};

} // namespace physics
} // namespace nve
