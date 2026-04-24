#include "world/World.hpp"
#include "core/LogManager.hpp"
#include "core/ChunkPool.hpp"
#include "physics/BlockShapeRegistry.hpp"
#include <cmath>
#include <algorithm>

namespace nve::world {

/**
 * @brief World 构造函数
 */
World::World() {
    NVE_CORE_INFO("World created, initial chunk count: {}", m_chunks.size());
}

/**
 * @brief 获取区块
 * @param chunkX 区块 X 坐标
 * @param chunkZ 区块 Z 坐标
 * @return 区块
 */
nve::core::IntrusivePtr<Chunk> World::getChunk(i32 chunkX, i32 chunkZ) {
    auto it = m_chunks.find({chunkX, chunkZ});
    if (it != m_chunks.end()) {
        return it->second;
    }
    return {}; // 返回空的 IntrusivePtr
}

/**
 * @brief 加载区块
 * @param chunkX 区块 X 坐标
 * @param chunkZ 区块 Z 坐标
 * @return 区块
 */
Result<nve::core::IntrusivePtr<Chunk>, WorldError> World::loadChunk(i32 chunkX, i32 chunkZ) {
    ChunkKey key = {chunkX, chunkZ};
    auto it = m_chunks.find(key);
    if (it != m_chunks.end()) {
        return it->second;
    }
    NVE_CORE_INFO("Loading new chunk at ({}, {})", chunkX, chunkZ);
    try {
        auto chunk = nve::core::ChunkPool::getInstance().acquire(chunkX, chunkZ);
        m_chunks[key] = chunk;
        NVE_CORE_INFO("Chunk at ({}, {}) loaded successfully, total chunks: {}", chunkX, chunkZ, m_chunks.size());
        return chunk;
    } catch (const std::bad_alloc& e) {
        NVE_CORE_ERROR("Failed to allocate memory for chunk at ({}, {}): {}", chunkX, chunkZ, e.what());
        return std::unexpected(WorldError::OutOfMemory);
    } catch (const std::exception& e) {
        NVE_CORE_ERROR("Failed to create chunk at ({}, {}): {}", chunkX, chunkZ, e.what());
        return std::unexpected(WorldError::ChunkCreationFailed);
    }
}

/**
 * @brief 卸载区块
 * @param chunkX 区块 X 坐标
 * @param chunkZ 区块 Z 坐标
 */
void World::unloadChunk(i32 chunkX, i32 chunkZ) {
    NVE_CORE_INFO("Unloading chunk at ({}, {})", chunkX, chunkZ);
    size_t beforeSize = m_chunks.size();
    m_chunks.erase({chunkX, chunkZ});
    size_t afterSize = m_chunks.size();
    if (afterSize < beforeSize) {
        NVE_CORE_INFO("Chunk at ({}, {}) unloaded successfully, total chunks: {}", chunkX, chunkZ, afterSize);
    } else {
        NVE_CORE_WARN("Failed to unload chunk at ({}, {}), chunk not found", chunkX, chunkZ);
    }
}

/**
 * @brief 卸载超出视距的区块
 * @param playerChunkX 玩家所在区块 X 坐标
 * @param playerChunkZ 玩家所在区块 Z 坐标
 * @param viewDistance 视距
 */
void World::unloadDistantChunks(i32 playerChunkX, i32 playerChunkZ, i32 viewDistance) {
    std::vector<ChunkKey> chunksToUnload;
    
    for (const auto& [key, chunk] : m_chunks) {
        i32 chunkX = key.x;
        i32 chunkZ = key.z;
        
        i32 distanceX = std::abs(chunkX - playerChunkX);
        i32 distanceZ = std::abs(chunkZ - playerChunkZ);
        
        if (distanceX > viewDistance || distanceZ > viewDistance) {
            chunksToUnload.push_back(key);
        }
    }
    
    for (const auto& key : chunksToUnload) {
        unloadChunk(key.x, key.z);
    }
}

/**
 * @brief 获取方块 ID
 * @param worldX 世界 X 坐标
 * @param worldY 世界 Y 坐标
 * @param worldZ 世界 Z 坐标
 * @return 方块 ID
 */
u8 World::getBlockId(i32 worldX, i32 worldY, i32 worldZ) const {
    i32 chunkX = worldToChunkCoord(worldX);
    i32 chunkZ = worldToChunkCoord(worldZ);
    i32 localX = worldToLocalCoord(worldX);
    i32 localZ = worldToLocalCoord(worldZ);
    
    auto it = m_chunks.find({chunkX, chunkZ});
    if (it != m_chunks.end()) {
        return it->second->getBlockId(localX, worldY, localZ);
    }
    return 0;
}

/**
 * @brief 设置方块 ID
 * @param worldX 世界 X 坐标
 * @param worldY 世界 Y 坐标
 * @param worldZ 世界 Z 坐标
 * @param id 方块 ID
 */
void World::setBlockId(i32 worldX, i32 worldY, i32 worldZ, u8 id) {
    i32 chunkX = worldToChunkCoord(worldX);
    i32 chunkZ = worldToChunkCoord(worldZ);
    i32 localX = worldToLocalCoord(worldX);
    i32 localZ = worldToLocalCoord(worldZ);
    
    auto it = m_chunks.find({chunkX, chunkZ});
    if (it != m_chunks.end()) {
        NVE_CORE_DEBUG("Setting block at world position ({}, {}, {}), chunk ({}, {}), local ({}, {}) to ID = {}", 
            worldX, worldY, worldZ, chunkX, chunkZ, localX, localZ, id);
        it->second->setBlockId(localX, worldY, localZ, id);
    } else {
        NVE_CORE_WARN("Chunk at ({}, {}) not found for setting block at ({}, {}, {})", 
            chunkX, chunkZ, worldX, worldY, worldZ);
    }
}

// ============================================
// 碰撞查询方法实现
// ============================================

std::vector<nve::physics::AABB> World::getCollisionAABBs(const nve::physics::AABB& aabb) const {
    std::vector<nve::physics::AABB> result;

    // 计算 AABB 覆盖的方块范围
    glm::vec3 boxMin = aabb.getMin();
    glm::vec3 boxMax = aabb.getMax();

    i32 startX = static_cast<i32>(std::floor(boxMin.x));
    i32 startY = static_cast<i32>(std::floor(boxMin.y));
    i32 startZ = static_cast<i32>(std::floor(boxMin.z));
    i32 endX = static_cast<i32>(std::ceil(boxMax.x));
    i32 endY = static_cast<i32>(std::ceil(boxMax.y));
    i32 endZ = static_cast<i32>(std::ceil(boxMax.z));

    // 遍历所有可能的方块
    for (i32 x = startX; x <= endX; ++x) {
        for (i32 y = startY; y <= endY; ++y) {
            for (i32 z = startZ; z <= endZ; ++z) {
                auto shape = getBlockShape(x, y, z);
                if (shape) {
                    // 获取该方块的所有 AABB（已包含偏移）
                    auto transformedAABBs = shape->getTransformedAABBs();
                    result.insert(result.end(), transformedAABBs.begin(), transformedAABBs.end());
                }
            }
        }
    }

    return result;
}

std::optional<nve::physics::VoxelShape> World::getBlockShape(i32 worldX, i32 worldY, i32 worldZ) const {
    u8 blockId = getBlockId(worldX, worldY, worldZ);
    
    // 空气方块没有形状
    if (blockId == nve::physics::BlockShapeRegistry::AIR) {
        return std::nullopt;
    }

    // 从注册表获取形状
    const auto& shape = nve::physics::BlockShapeRegistry::getInstance().getShape(blockId);
    if (shape.isEmpty()) {
        return std::nullopt;
    }

    // 复制形状并设置偏移
    nve::physics::VoxelShape result = shape;
    result.setOffset(glm::vec3(static_cast<float>(worldX), static_cast<float>(worldY), static_cast<float>(worldZ)));
    return result;
}

std::optional<nve::physics::VoxelShape::RayHit> World::raycast(
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance
) const {
    // 检查输入有效性
    if (maxDistance <= 0.0f) {
        return std::nullopt;
    }

    // 检查方向向量长度 - 防止除零
    float dirLength = glm::length(direction);
    if (dirLength < std::numeric_limits<float>::epsilon()) {
        return std::nullopt;
    }

    // 归一化方向向量
    glm::vec3 dir = direction / dirLength;

    // 使用步进法遍历方块
    float t = 0.0f;

    // 计算步长
    glm::vec3 step = glm::sign(dir);
    glm::vec3 tDelta;
    for (int i = 0; i < 3; ++i) {
        if (std::abs(dir[i]) > 0.0001f) {
            tDelta[i] = 1.0f / std::abs(dir[i]);
        } else {
            tDelta[i] = std::numeric_limits<float>::infinity();
        }
    }

    // 计算初始 tMax
    glm::vec3 currentBlock = glm::floor(origin);
    glm::vec3 tMax;
    for (int i = 0; i < 3; ++i) {
        if (dir[i] > 0.0001f) {
            tMax[i] = (currentBlock[i] + 1.0f - origin[i]) / dir[i];
        } else if (dir[i] < -0.0001f) {
            tMax[i] = (currentBlock[i] - origin[i]) / dir[i];
        } else {
            tMax[i] = std::numeric_limits<float>::infinity();
        }
    }

    std::optional<nve::physics::VoxelShape::RayHit> closestHit;
    float closestT = maxDistance + 1.0f; // 比最大距离稍大

    const int maxSteps = static_cast<int>(maxDistance * 2) + 10; // 限制步数防止无限循环
    int steps = 0;

    while (t < maxDistance && steps < maxSteps) {
        // 获取当前方块的形状
        auto shape = getBlockShape(
            static_cast<i32>(currentBlock.x),
            static_cast<i32>(currentBlock.y),
            static_cast<i32>(currentBlock.z)
        );

        if (shape) {
            // 测试射线与该方块形状的碰撞
            auto hit = shape->rayIntersect(origin, dir, maxDistance);
            if (hit && hit->tNear < closestT && hit->tNear >= -0.0001f) { // 容许轻微负值
                closestT = hit->tNear;
                closestHit = hit;
            }
        }

        // 移动到下一个方块
        if (tMax.x < tMax.y && tMax.x < tMax.z) {
            t = tMax.x;
            tMax.x += tDelta.x;
            currentBlock.x += step.x;
        } else if (tMax.y < tMax.z) {
            t = tMax.y;
            tMax.y += tDelta.y;
            currentBlock.y += step.y;
        } else {
            t = tMax.z;
            tMax.z += tDelta.z;
            currentBlock.z += step.z;
        }

        steps++;
    }

    return closestHit;
}

nve::physics::VoxelShape::CollisionResult World::moveAndCollide(
    const nve::physics::AABB& aabb,
    const glm::vec3& movement
) const {
    // 获取所有可能碰撞的 AABB
    nve::physics::AABB expandedAABB = aabb.expand(movement);
    auto colliders = getCollisionAABBs(expandedAABB);

    nve::physics::VoxelShape::CollisionResult result;
    result.collided = false;
    result.correction = glm::vec3(0.0f);
    result.penetrationDepth = 0.0f;
    result.normal = glm::vec3(0.0f);

    if (colliders.empty()) {
        return result;
    }

    // 使用分轴碰撞解决
    glm::vec3 remainingMovement = movement;
    glm::vec3 totalCorrection(0.0f);

    // 按照 Y, X, Z 的顺序处理
    int axes[] = {1, 0, 2};

    for (int axis : axes) {
        float axisMovement = remainingMovement[axis];
        if (std::abs(axisMovement) < 0.0001f) {
            continue;
        }

        float sign = axisMovement > 0.0f ? 1.0f : -1.0f;
        float closestHit = axisMovement;

        // 检查每个碰撞器
        for (const auto& collider : colliders) {
            // 检查其他轴是否重叠
            bool overlaps = true;
            for (int otherAxis = 0; otherAxis < 3; ++otherAxis) {
                if (otherAxis == axis) continue;
                float movingMin = aabb.getMin()[otherAxis] + totalCorrection[otherAxis];
                float movingMax = aabb.getMax()[otherAxis] + totalCorrection[otherAxis];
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

            // 计算该轴上的碰撞距离
            float movingMin = aabb.getMin()[axis] + totalCorrection[axis];
            float movingMax = aabb.getMax()[axis] + totalCorrection[axis];
            float colliderMin = collider.getMin()[axis];
            float colliderMax = collider.getMax()[axis];

            float hitDistance;
            if (sign > 0.0f) {
                hitDistance = colliderMin - movingMax;
            } else {
                hitDistance = colliderMax - movingMin;
            }

            // 检查是否会发生碰撞且比当前最近的更近
            if ((sign > 0.0f && hitDistance <= closestHit && hitDistance >= 0.0f) ||
                (sign < 0.0f && hitDistance >= closestHit && hitDistance <= 0.0f)) {
                closestHit = hitDistance;
            }
        }

        // 应用碰撞校正
        if (closestHit != axisMovement) {
            totalCorrection[axis] = closestHit - axisMovement;
            remainingMovement[axis] = closestHit - 0.0001f * sign;
            result.collided = true;

            // 设置碰撞法线
            result.normal[axis] = -sign;
        }
    }

    if (result.collided) {
        result.correction = totalCorrection;
        result.penetrationDepth = glm::length(totalCorrection);
    }

    return result;
}

std::optional<i32> World::getGroundHeight(i32 worldX, i32 worldZ, i32 searchMinY, i32 searchMaxY) const {
    // 从高到低搜索，找到最上面的实心方块
    for (i32 y = searchMaxY; y >= searchMinY; --y) {
        u8 blockId = getBlockId(worldX, y, worldZ);
        // 如果方块不是空气（0），则这是地面的顶部
        if (blockId != 0) {
            // 返回地面上方 +1 的位置（这样玩家就会站在地面上）
            return y + 1;
        }
    }
    // 没有找到合适的地面
    return std::nullopt;
}

} // namespace nve::world
