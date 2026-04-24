#include "physics/BlockShapeRegistry.hpp"

namespace nve {

namespace physics {

// ============================================
// 静态成员初始化
// ============================================

std::unique_ptr<BlockShapeRegistry> BlockShapeRegistry::s_instance = nullptr;

// ============================================
// 构造函数实现
// ============================================

BlockShapeRegistry& BlockShapeRegistry::getInstance() noexcept {
    if (!s_instance) {
        s_instance = std::make_unique<BlockShapeRegistry>();
    }
    return *s_instance;
}

BlockShapeRegistry::BlockShapeRegistry()
    : m_defaultShape(VoxelShape::block()) {
    initializeStandardShapes();
}

// ============================================
// 注册表操作实现
// ============================================

void BlockShapeRegistry::registerShape(BlockId id, const VoxelShape& shape) noexcept {
    m_shapes[id] = shape;
}

const VoxelShape& BlockShapeRegistry::getShape(BlockId id) const noexcept {
    auto it = m_shapes.find(id);
    if (it != m_shapes.end()) {
        return it->second;
    }
    return m_defaultShape;
}

bool BlockShapeRegistry::hasShape(BlockId id) const noexcept {
    return m_shapes.find(id) != m_shapes.end();
}

void BlockShapeRegistry::setDefaultShape(const VoxelShape& shape) noexcept {
    m_defaultShape = shape;
}

const VoxelShape& BlockShapeRegistry::getDefaultShape() const noexcept {
    return m_defaultShape;
}

void BlockShapeRegistry::clear() noexcept {
    m_shapes.clear();
}

// ============================================
// 标准形状初始化
// ============================================

void BlockShapeRegistry::initializeStandardShapes() noexcept {
    // 空气没有碰撞形状
    m_shapes[AIR] = VoxelShape();

    // 标准方块形状
    m_shapes[STONE] = VoxelShape::block();
    m_shapes[DIRT] = VoxelShape::block();
    m_shapes[GRASS] = VoxelShape::block();
    m_shapes[WOOD] = VoxelShape::block();
    m_shapes[SAND] = VoxelShape::block();
    m_shapes[GLASS] = VoxelShape::block();

    // 树叶有轻微的缩小
    VoxelShape leafShape = VoxelShape::block();
    // 这里可以添加自定义形状...
    m_shapes[LEAVES] = leafShape;

    // 水有特殊的形状（可以穿透或流动）
    VoxelShape waterShape = VoxelShape::block();
    m_shapes[WATER] = waterShape;

    // 台阶形状
    m_shapes[SLAB] = VoxelShape::slab(false);

    // 楼梯形状（朝北，不颠倒）
    m_shapes[STAIRS] = VoxelShape::stairs(0, false);

    // 栅栏形状（四个方向都有延伸）
    m_shapes[FENCE] = VoxelShape::fence(true, true, true, true);

    // 门形状（关闭状态）
    m_shapes[DOOR] = VoxelShape::door(false, 0, false);
}

} // namespace physics
} // namespace nve
