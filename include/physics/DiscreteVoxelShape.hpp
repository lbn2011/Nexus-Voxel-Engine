#pragma once

#include "physics/AABB.hpp"
#include <vector>
#include <bitset>
#include <array>
#include <glm/glm.hpp>

namespace nve {

namespace physics {

/**
 * @brief 离散体素形状类
 * 
 * 用于表示由体素组成的复杂形状，使用 BitSet 高效存储，
 * 支持扫描线算法优化连续体素的合并。
 */
class DiscreteVoxelShape {
public:
    /**
     * @brief 体素形状的最大尺寸（每个方向）
     */
    static constexpr int MAX_SIZE = 32;
    static constexpr int TOTAL_VOXELS = MAX_SIZE * MAX_SIZE * MAX_SIZE;

private:
    std::bitset<TOTAL_VOXELS> m_voxels; // 体素数据
    std::vector<AABB> m_mergedAABBs;     // 合并后的 AABB 列表
    bool m_isOptimized;                  // 是否已优化
    glm::vec3 m_offset;                  // 偏移量（用于将局部坐标转换为世界坐标）

public:
    // ============================================
    // 构造函数
    // ============================================

    /**
     * @brief 默认构造函数，创建一个空的形状
     */
    DiscreteVoxelShape() noexcept;

    /**
     * @brief 拷贝构造函数
     */
    DiscreteVoxelShape(const DiscreteVoxelShape& other) noexcept = default;

    /**
     * @brief 移动构造函数
     */
    DiscreteVoxelShape(DiscreteVoxelShape&& other) noexcept = default;

    /**
     * @brief 从单个立方体创建形状
     */
    explicit DiscreteVoxelShape(const AABB& aabb) noexcept;

    /**
     * @brief 从体素位置列表创建形状
     */
    DiscreteVoxelShape(const std::vector<glm::ivec3>& positions) noexcept;

    // ============================================
    // 赋值运算符
    // ============================================

    DiscreteVoxelShape& operator=(const DiscreteVoxelShape& other) noexcept = default;
    DiscreteVoxelShape& operator=(DiscreteVoxelShape&& other) noexcept = default;

    // ============================================
    // 体素操作方法
    // ============================================

    /**
     * @brief 设置某个位置的体素
     * @param x X 坐标（0 到 MAX_SIZE-1）
     * @param y Y 坐标（0 到 MAX_SIZE-1）
     * @param z Z 坐标（0 到 MAX_SIZE-1）
     * @param value 是否有体素
     */
    void setVoxel(int x, int y, int z, bool value) noexcept;

    /**
     * @brief 设置某个位置的体素
     * @param pos 坐标
     * @param value 是否有体素
     */
    void setVoxel(const glm::ivec3& pos, bool value) noexcept;

    /**
     * @brief 获取某个位置的体素
     * @param x X 坐标
     * @param y Y 坐标
     * @param z Z 坐标
     * @return 如果有体素返回 true
     */
    [[nodiscard]] bool getVoxel(int x, int y, int z) const noexcept;

    /**
     * @brief 获取某个位置的体素
     * @param pos 坐标
     * @return 如果有体素返回 true
     */
    [[nodiscard]] bool getVoxel(const glm::ivec3& pos) const noexcept;

    /**
     * @brief 检查坐标是否在有效范围内
     */
    [[nodiscard]] static bool isValidPosition(int x, int y, int z) noexcept;

    /**
     * @brief 检查坐标是否在有效范围内
     */
    [[nodiscard]] static bool isValidPosition(const glm::ivec3& pos) noexcept;

    // ============================================
    // 优化方法
    // ============================================

    /**
     * @brief 使用扫描线算法优化形状
     * 将连续的体素合并为尽可能大的 AABB
     */
    void optimize() noexcept;

    /**
     * @brief 是否已优化
     */
    [[nodiscard]] bool isOptimized() const noexcept;

    /**
     * @brief 获取合并后的 AABB 列表
     */
    [[nodiscard]] const std::vector<AABB>& getMergedAABBs() const noexcept;

    // ============================================
    // 形状操作
    // ============================================

    /**
     * @brief 与另一个形状合并
     * @param other 另一个形状
     * @return 合并后的新形状
     */
    [[nodiscard]] DiscreteVoxelShape merge(const DiscreteVoxelShape& other) const noexcept;

    /**
     * @brief 计算与另一个形状的交集
     * @param other 另一个形状
     * @return 交集形状
     */
    [[nodiscard]] DiscreteVoxelShape intersect(const DiscreteVoxelShape& other) const noexcept;

    /**
     * @brief 计算与另一个形状的差集
     * @param other 另一个形状
     * @return 差集形状
     */
    [[nodiscard]] DiscreteVoxelShape subtract(const DiscreteVoxelShape& other) const noexcept;

    /**
     * @brief 原地与另一个形状合并
     */
    void mergeInPlace(const DiscreteVoxelShape& other) noexcept;

    /**
     * @brief 原地计算与另一个形状的交集
     */
    void intersectInPlace(const DiscreteVoxelShape& other) noexcept;

    /**
     * @brief 原地计算与另一个形状的差集
     */
    void subtractInPlace(const DiscreteVoxelShape& other) noexcept;

    // ============================================
    // 偏移操作
    // ============================================

    /**
     * @brief 设置偏移量
     */
    void setOffset(const glm::vec3& offset) noexcept;

    /**
     * @brief 获取偏移量
     */
    [[nodiscard]] const glm::vec3& getOffset() const noexcept;

    /**
     * @brief 获取应用了偏移的合并 AABB 列表
     */
    [[nodiscard]] std::vector<AABB> getTransformedAABBs() const noexcept;

    // ============================================
    // 查询方法
    // ============================================

    /**
     * @brief 检查是否为空
     */
    [[nodiscard]] bool isEmpty() const noexcept;

    /**
     * @brief 获取体素总数
     */
    [[nodiscard]] size_t getVoxelCount() const noexcept;

    /**
     * @brief 获取包围整个形状的 AABB
     */
    [[nodiscard]] AABB getBoundingBox() const noexcept;

    /**
     * @brief 检测与 AABB 的相交
     */
    [[nodiscard]] bool intersects(const AABB& aabb) const noexcept;

    /**
     * @brief 检测与点的相交
     */
    [[nodiscard]] bool contains(const glm::vec3& point) const noexcept;

    /**
     * @brief 获取所有体素位置
     */
    [[nodiscard]] std::vector<glm::ivec3> getVoxelPositions() const noexcept;

    // ============================================
    // 静态工厂方法
    // ============================================

    /**
     * @brief 创建一个完整的立方体形状
     */
    [[nodiscard]] static DiscreteVoxelShape fullCube(int size = 16) noexcept;

    /**
     * @brief 创建一个台阶形状
     */
    [[nodiscard]] static DiscreteVoxelShape slab(bool upper = false) noexcept;

    /**
     * @brief 创建一个楼梯形状
     */
    [[nodiscard]] static DiscreteVoxelShape stairs(int facing = 0, bool upsideDown = false) noexcept;

    /**
     * @brief 创建一个栅栏形状
     */
    [[nodiscard]] static DiscreteVoxelShape fence(bool north, bool south, bool east, bool west) noexcept;

private:
    /**
     * @brief 计算体素在 BitSet 中的索引
     */
    [[nodiscard]] static size_t getVoxelIndex(int x, int y, int z) noexcept;

    /**
     * @brief 实现扫描线合并算法
     */
    void performScanlineOptimization() noexcept;
};

} // namespace physics
} // namespace nve
