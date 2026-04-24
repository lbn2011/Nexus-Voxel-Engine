#pragma once

#include "physics/VoxelShape.hpp"
#include <unordered_map>
#include <memory>
#include <string>
#include <cstdint>

namespace nve {

namespace physics {

/**
 * @brief 方块形状注册表
 * 
 * 管理各种方块类型的形状，提供快速查找和注册功能。
 */
class BlockShapeRegistry {
public:
    /**
     * @brief 方块 ID 类型
     */
    using BlockId = uint16_t;

private:
    std::unordered_map<BlockId, VoxelShape> m_shapes;
    VoxelShape m_defaultShape;
    static std::unique_ptr<BlockShapeRegistry> s_instance;

public:
    // ============================================
    // 构造函数（单件模式
    // ============================================

    /**
     * @brief 获取实例
     */
    [[nodiscard]] static BlockShapeRegistry& getInstance() noexcept;

    /**
     * @brief 私有构造函数
     */
    BlockShapeRegistry();

    // ============================================
    // 注册表操作
    // ============================================

    /**
     * @brief 注册一个方块形状
     */
    void registerShape(BlockId id, const VoxelShape& shape) noexcept;

    /**
     * @brief 获取方块形状
     */
    [[nodiscard]] const VoxelShape& getShape(BlockId id) const noexcept;

    /**
     * @brief 检查是否有特定形状
     */
    [[nodiscard]] bool hasShape(BlockId id) const noexcept;

    /**
     * @brief 设置默认形状
     */
    void setDefaultShape(const VoxelShape& shape) noexcept;

    /**
     * @brief 获取默认形状
     */
    [[nodiscard]] const VoxelShape& getDefaultShape() const noexcept;

    /**
     * @brief 清空注册表
     */
    void clear() noexcept;

    // ============================================
    // 标准方块 ID 常量
    // ============================================

    static constexpr BlockId AIR = 0;
    static constexpr BlockId STONE = 1;
    static constexpr BlockId DIRT = 2;
    static constexpr BlockId GRASS = 3;
    static constexpr BlockId WOOD = 4;
    static constexpr BlockId LEAVES = 5;
    static constexpr BlockId SAND = 6;
    static constexpr BlockId WATER = 7;
    static constexpr BlockId SLAB = 8;
    static constexpr BlockId STAIRS = 9;
    static constexpr BlockId FENCE = 10;
    static constexpr BlockId GLASS = 11;
    static constexpr BlockId DOOR = 12;

    /**
     * @brief 初始化标准形状
     */
    void initializeStandardShapes() noexcept;
};

} // namespace physics
} // namespace nve
