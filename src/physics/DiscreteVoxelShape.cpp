#include "physics/DiscreteVoxelShape.hpp"
#include <algorithm>
#include <limits>

namespace nve {

namespace physics {

// ============================================
// 构造函数实现
// ============================================

DiscreteVoxelShape::DiscreteVoxelShape() noexcept
    : m_isOptimized(false)
    , m_offset(0.0f) {
}

DiscreteVoxelShape::DiscreteVoxelShape(const AABB& aabb) noexcept
    : m_isOptimized(false)
    , m_offset(0.0f) {
    // 将 AABB 转换为体素
    // 这里我们假设 AABB 在局部坐标系中，范围是 0 到 1
    for (int x = 0; x < MAX_SIZE; ++x) {
        for (int y = 0; y < MAX_SIZE; ++y) {
            for (int z = 0; z < MAX_SIZE; ++z) {
                glm::vec3 pos(
                    static_cast<float>(x) / static_cast<float>(MAX_SIZE),
                    static_cast<float>(y) / static_cast<float>(MAX_SIZE),
                    static_cast<float>(z) / static_cast<float>(MAX_SIZE)
                );
                if (aabb.contains(pos)) {
                    setVoxel(x, y, z, true);
                }
            }
        }
    }
}

DiscreteVoxelShape::DiscreteVoxelShape(const std::vector<glm::ivec3>& positions) noexcept
    : m_isOptimized(false)
    , m_offset(0.0f) {
    for (const auto& pos : positions) {
        setVoxel(pos, true);
    }
}

// ============================================
// 体素操作方法实现
// ============================================

void DiscreteVoxelShape::setVoxel(int x, int y, int z, bool value) noexcept {
    if (isValidPosition(x, y, z)) {
        m_voxels.set(getVoxelIndex(x, y, z), value);
        m_isOptimized = false;
    }
}

void DiscreteVoxelShape::setVoxel(const glm::ivec3& pos, bool value) noexcept {
    setVoxel(pos.x, pos.y, pos.z, value);
}

bool DiscreteVoxelShape::getVoxel(int x, int y, int z) const noexcept {
    if (!isValidPosition(x, y, z)) {
        return false;
    }
    return m_voxels.test(getVoxelIndex(x, y, z));
}

bool DiscreteVoxelShape::getVoxel(const glm::ivec3& pos) const noexcept {
    return getVoxel(pos.x, pos.y, pos.z);
}

bool DiscreteVoxelShape::isValidPosition(int x, int y, int z) noexcept {
    return x >= 0 && x < MAX_SIZE && y >= 0 && y < MAX_SIZE && z >= 0 && z < MAX_SIZE;
}

bool DiscreteVoxelShape::isValidPosition(const glm::ivec3& pos) noexcept {
    return isValidPosition(pos.x, pos.y, pos.z);
}

// ============================================
// 优化方法实现
// ============================================

void DiscreteVoxelShape::optimize() noexcept {
    if (m_isOptimized) {
        return;
    }
    m_mergedAABBs.clear();
    performScanlineOptimization();
    m_isOptimized = true;
}

bool DiscreteVoxelShape::isOptimized() const noexcept {
    return m_isOptimized;
}

const std::vector<AABB>& DiscreteVoxelShape::getMergedAABBs() const noexcept {
    return m_mergedAABBs;
}

// ============================================
// 形状操作实现
// ============================================

DiscreteVoxelShape DiscreteVoxelShape::merge(const DiscreteVoxelShape& other) const noexcept {
    DiscreteVoxelShape result(*this);
    result.mergeInPlace(other);
    return result;
}

DiscreteVoxelShape DiscreteVoxelShape::intersect(const DiscreteVoxelShape& other) const noexcept {
    DiscreteVoxelShape result(*this);
    result.intersectInPlace(other);
    return result;
}

DiscreteVoxelShape DiscreteVoxelShape::subtract(const DiscreteVoxelShape& other) const noexcept {
    DiscreteVoxelShape result(*this);
    result.subtractInPlace(other);
    return result;
}

void DiscreteVoxelShape::mergeInPlace(const DiscreteVoxelShape& other) noexcept {
    m_voxels |= other.m_voxels;
    m_isOptimized = false;
}

void DiscreteVoxelShape::intersectInPlace(const DiscreteVoxelShape& other) noexcept {
    m_voxels &= other.m_voxels;
    m_isOptimized = false;
}

void DiscreteVoxelShape::subtractInPlace(const DiscreteVoxelShape& other) noexcept {
    m_voxels &= ~other.m_voxels;
    m_isOptimized = false;
}

// ============================================
// 偏移操作实现
// ============================================

void DiscreteVoxelShape::setOffset(const glm::vec3& offset) noexcept {
    m_offset = offset;
}

const glm::vec3& DiscreteVoxelShape::getOffset() const noexcept {
    return m_offset;
}

std::vector<AABB> DiscreteVoxelShape::getTransformedAABBs() const noexcept {
    std::vector<AABB> result;
    result.reserve(m_mergedAABBs.size());
    for (const auto& aabb : m_mergedAABBs) {
        result.push_back(aabb.move(m_offset));
    }
    return result;
}

// ============================================
// 查询方法实现
// ============================================

bool DiscreteVoxelShape::isEmpty() const noexcept {
    return m_voxels.none();
}

size_t DiscreteVoxelShape::getVoxelCount() const noexcept {
    return m_voxels.count();
}

AABB DiscreteVoxelShape::getBoundingBox() const noexcept {
    if (isEmpty()) {
        return AABB();
    }

    int minX = MAX_SIZE, minY = MAX_SIZE, minZ = MAX_SIZE;
    int maxX = -1, maxY = -1, maxZ = -1;

    for (int x = 0; x < MAX_SIZE; ++x) {
        for (int y = 0; y < MAX_SIZE; ++y) {
            for (int z = 0; z < MAX_SIZE; ++z) {
                if (getVoxel(x, y, z)) {
                    minX = std::min(minX, x);
                    minY = std::min(minY, y);
                    minZ = std::min(minZ, z);
                    maxX = std::max(maxX, x);
                    maxY = std::max(maxY, y);
                    maxZ = std::max(maxZ, z);
                }
            }
        }
    }

    float scale = 1.0f / static_cast<float>(MAX_SIZE);
    return AABB(
        glm::vec3(
            static_cast<float>(minX) * scale,
            static_cast<float>(minY) * scale,
            static_cast<float>(minZ) * scale
        ),
        glm::vec3(
            static_cast<float>(maxX + 1) * scale,
            static_cast<float>(maxY + 1) * scale,
            static_cast<float>(maxZ + 1) * scale
        )
    ).move(m_offset);
}

bool DiscreteVoxelShape::intersects(const AABB& aabb) const noexcept {
    // 首先检查与包围盒的相交
    AABB ourBB = getBoundingBox();
    if (!ourBB.intersects(aabb)) {
        return false;
    }

    // 确保已优化
    const_cast<DiscreteVoxelShape*>(this)->optimize();

    // 检查与每个合并 AABB 的相交
    for (const auto& merged : m_mergedAABBs) {
        AABB transformed = merged.move(m_offset);
        if (transformed.intersects(aabb)) {
            return true;
        }
    }

    return false;
}

bool DiscreteVoxelShape::contains(const glm::vec3& point) const noexcept {
    // 将点转换为局部坐标
    glm::vec3 localPoint = point - m_offset;

    // 首先检查点是否在 0-1 范围内
    if (localPoint.x < 0.0f || localPoint.x > 1.0f ||
        localPoint.y < 0.0f || localPoint.y > 1.0f ||
        localPoint.z < 0.0f || localPoint.z > 1.0f) {
        return false;
    }

    // 转换为体素坐标
    float scale = static_cast<float>(MAX_SIZE);
    int x = static_cast<int>(localPoint.x * scale);
    int y = static_cast<int>(localPoint.y * scale);
    int z = static_cast<int>(localPoint.z * scale);

    // 确保坐标在有效范围内
    x = std::max(0, std::min(x, MAX_SIZE - 1));
    y = std::max(0, std::min(y, MAX_SIZE - 1));
    z = std::max(0, std::min(z, MAX_SIZE - 1));

    return getVoxel(x, y, z);
}

std::vector<glm::ivec3> DiscreteVoxelShape::getVoxelPositions() const noexcept {
    std::vector<glm::ivec3> positions;
    for (int x = 0; x < MAX_SIZE; ++x) {
        for (int y = 0; y < MAX_SIZE; ++y) {
            for (int z = 0; z < MAX_SIZE; ++z) {
                if (getVoxel(x, y, z)) {
                    positions.emplace_back(x, y, z);
                }
            }
        }
    }
    return positions;
}

// ============================================
// 静态工厂方法实现
// ============================================

DiscreteVoxelShape DiscreteVoxelShape::fullCube(int size) noexcept {
    DiscreteVoxelShape shape;
    int actualSize = std::min(size, MAX_SIZE);
    for (int x = 0; x < actualSize; ++x) {
        for (int y = 0; y < actualSize; ++y) {
            for (int z = 0; z < actualSize; ++z) {
                shape.setVoxel(x, y, z, true);
            }
        }
    }
    return shape;
}

DiscreteVoxelShape DiscreteVoxelShape::slab(bool upper) noexcept {
    DiscreteVoxelShape shape;
    int halfSize = MAX_SIZE / 2;
    int startY = upper ? halfSize : 0;
    int endY = upper ? MAX_SIZE : halfSize;

    for (int x = 0; x < MAX_SIZE; ++x) {
        for (int y = startY; y < endY; ++y) {
            for (int z = 0; z < MAX_SIZE; ++z) {
                shape.setVoxel(x, y, z, true);
            }
        }
    }
    return shape;
}

DiscreteVoxelShape DiscreteVoxelShape::stairs(int facing, bool upsideDown) noexcept {
    DiscreteVoxelShape shape;
    int halfSize = MAX_SIZE / 2;

    for (int x = 0; x < MAX_SIZE; ++x) {
        for (int y = 0; y < MAX_SIZE; ++y) {
            for (int z = 0; z < MAX_SIZE; ++z) {
                // 基础：下台阶（或上台阶如果upsideDown）
                bool isStair = y < halfSize;
                if (upsideDown) {
                    isStair = y >= halfSize;
                }

                // 根据朝向添加斜边
                switch (facing % 4) {
                    case 0: // 北
                        if (z < halfSize) {
                            isStair = true;
                        }
                        break;
                    case 1: // 东
                        if (x >= halfSize) {
                            isStair = true;
                        }
                        break;
                    case 2: // 南
                        if (z >= halfSize) {
                            isStair = true;
                        }
                        break;
                    case 3: // 西
                        if (x < halfSize) {
                            isStair = true;
                        }
                        break;
                }

                // 如果是颠倒的，取反
                if (upsideDown) {
                    isStair = !isStair;
                    // 确保至少有一半
                    if (y >= halfSize) {
                        isStair = true;
                    }
                }

                shape.setVoxel(x, y, z, isStair);
            }
        }
    }
    return shape;
}

DiscreteVoxelShape DiscreteVoxelShape::fence(bool north, bool south, bool east, bool west) noexcept {
    DiscreteVoxelShape shape;
    int centerSize = MAX_SIZE / 4;
    int centerStart = MAX_SIZE / 2 - centerSize / 2;
    int centerEnd = MAX_SIZE / 2 + centerSize / 2;

    // 中心柱子
    for (int x = centerStart; x < centerEnd; ++x) {
        for (int y = 0; y < MAX_SIZE; ++y) {
            for (int z = centerStart; z < centerEnd; ++z) {
                shape.setVoxel(x, y, z, true);
            }
        }
    }

    // 向北延伸
    if (north) {
        for (int x = centerStart; x < centerEnd; ++x) {
            for (int y = 0; y < MAX_SIZE; ++y) {
                for (int z = 0; z < centerStart; ++z) {
                    shape.setVoxel(x, y, z, true);
                }
            }
        }
    }

    // 向南延伸
    if (south) {
        for (int x = centerStart; x < centerEnd; ++x) {
            for (int y = 0; y < MAX_SIZE; ++y) {
                for (int z = centerEnd; z < MAX_SIZE; ++z) {
                    shape.setVoxel(x, y, z, true);
                }
            }
        }
    }

    // 向东延伸
    if (east) {
        for (int x = centerEnd; x < MAX_SIZE; ++x) {
            for (int y = 0; y < MAX_SIZE; ++y) {
                for (int z = centerStart; z < centerEnd; ++z) {
                    shape.setVoxel(x, y, z, true);
                }
            }
        }
    }

    // 向西延伸
    if (west) {
        for (int x = 0; x < centerStart; ++x) {
            for (int y = 0; y < MAX_SIZE; ++y) {
                for (int z = centerStart; z < centerEnd; ++z) {
                    shape.setVoxel(x, y, z, true);
                }
            }
        }
    }

    return shape;
}

// ============================================
// 私有方法实现
// ============================================

size_t DiscreteVoxelShape::getVoxelIndex(int x, int y, int z) noexcept {
    return static_cast<size_t>(x) +
           static_cast<size_t>(y) * static_cast<size_t>(MAX_SIZE) +
           static_cast<size_t>(z) * static_cast<size_t>(MAX_SIZE) * static_cast<size_t>(MAX_SIZE);
}

void DiscreteVoxelShape::performScanlineOptimization() noexcept {
    m_mergedAABBs.clear();

    // 用于跟踪哪些体素已被处理
    std::vector<bool> processed(TOTAL_VOXELS, false);
    float scale = 1.0f / static_cast<float>(MAX_SIZE);

    // 扫描线算法：逐 Y、Z、X 扫描，合并连续的体素
    for (int y = 0; y < MAX_SIZE; ++y) {
        for (int z = 0; z < MAX_SIZE; ++z) {
            int x = 0;
            while (x < MAX_SIZE) {
                // 找到连续的开始
                while (x < MAX_SIZE && (!getVoxel(x, y, z) || processed[getVoxelIndex(x, y, z)])) {
                    ++x;
                }
                if (x >= MAX_SIZE) {
                    break;
                }

                // 找到 X 方向连续的结束
                int startX = x;
                while (x < MAX_SIZE && getVoxel(x, y, z) && !processed[getVoxelIndex(x, y, z)]) {
                    ++x;
                }
                int endX = x - 1;

                // 尝试向 Z 方向扩展
                int startZ = z;
                int endZ = z;
                bool canExpandZ = true;
                while (canExpandZ && endZ + 1 < MAX_SIZE) {
                    canExpandZ = true;
                    for (int cx = startX; cx <= endX; ++cx) {
                        if (!getVoxel(cx, y, endZ + 1) || processed[getVoxelIndex(cx, y, endZ + 1)]) {
                            canExpandZ = false;
                            break;
                        }
                    }
                    if (canExpandZ) {
                        ++endZ;
                    }
                }

                // 尝试向 Y 方向扩展
                int startY = y;
                int endY = y;
                bool canExpandY = true;
                while (canExpandY && endY + 1 < MAX_SIZE) {
                    canExpandY = true;
                    for (int cy = endY + 1; cy <= endY + 1; ++cy) {
                        for (int cz = startZ; cz <= endZ; ++cz) {
                            for (int cx = startX; cx <= endX; ++cx) {
                                if (!getVoxel(cx, cy, cz) || processed[getVoxelIndex(cx, cy, cz)]) {
                                    canExpandY = false;
                                    break;
                                }
                            }
                            if (!canExpandY) break;
                        }
                        if (!canExpandY) break;
                    }
                    if (canExpandY) {
                        ++endY;
                    }
                }

                // 标记这些体素为已处理
                for (int cy = startY; cy <= endY; ++cy) {
                    for (int cz = startZ; cz <= endZ; ++cz) {
                        for (int cx = startX; cx <= endX; ++cx) {
                            processed[getVoxelIndex(cx, cy, cz)] = true;
                        }
                    }
                }

                // 创建合并的 AABB
                AABB merged(
                    glm::vec3(
                        static_cast<float>(startX) * scale,
                        static_cast<float>(startY) * scale,
                        static_cast<float>(startZ) * scale
                    ),
                    glm::vec3(
                        static_cast<float>(endX + 1) * scale,
                        static_cast<float>(endY + 1) * scale,
                        static_cast<float>(endZ + 1) * scale
                    )
                );
                m_mergedAABBs.push_back(merged);
            }
        }
    }
}

} // namespace physics
} // namespace nve
