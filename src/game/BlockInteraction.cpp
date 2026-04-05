#include "game/BlockInteraction.hpp"
#include "core/LogManager.hpp"
#include <cmath>

namespace nve::game {

/**
 * @brief 射线检测
 * @param world 世界
 * @param origin 射线起点
 * @param direction 射线方向
 * @return 射线命中结果
 */
RayHit BlockInteraction::rayCast(
    world::World& world,
    const glm::vec3& origin,
    const glm::vec3& direction) const {
    
    RayHit result;
    glm::vec3 currentPos = origin;
    glm::vec3 normalizedDir = glm::normalize(direction);
    
    for (float distance = 0.0f; distance < m_maxDistance; distance += m_stepSize) {
        glm::vec3 pos = currentPos + normalizedDir * distance;
        
        i32 worldX = static_cast<i32>(std::floor(pos.x));
        i32 worldY = static_cast<i32>(std::floor(pos.y));
        i32 worldZ = static_cast<i32>(std::floor(pos.z));
        
        i32 chunkX = worldX >> 4;
        i32 chunkZ = worldZ >> 4;
        u8 localX = static_cast<u8>(worldX & 0xF);
        u8 localY = static_cast<u8>(worldY);
        u8 localZ = static_cast<u8>(worldZ & 0xF);
        
        if (localY >= 0 && localY < 16) {
            auto* chunk = world.getChunk(chunkX, chunkZ);
            if (chunk) {
                u8 blockId = chunk->getBlockId(localX, localY, localZ);
                if (blockId != 0) {
                    result.hit = true;
                    result.position = pos;
                    result.chunkX = chunkX;
                    result.chunkZ = chunkZ;
                    result.blockX = localX;
                    result.blockY = localY;
                    result.blockZ = localZ;
                    result.blockId = blockId;
                    
                    glm::vec3 prevPos = currentPos + normalizedDir * (distance - m_stepSize);
                    glm::vec3 delta = pos - prevPos;
                    
                    if (std::abs(delta.x) > std::abs(delta.y) && std::abs(delta.x) > std::abs(delta.z)) {
                        result.normal = delta.x > 0 ? glm::vec3(-1, 0, 0) : glm::vec3(1, 0, 0);
                    } else if (std::abs(delta.y) > std::abs(delta.z)) {
                        result.normal = delta.y > 0 ? glm::vec3(0, -1, 0) : glm::vec3(0, 1, 0);
                    } else {
                        result.normal = delta.z > 0 ? glm::vec3(0, 0, -1) : glm::vec3(0, 0, 1);
                    }
                    
                    return result;
                }
            }
        }
    }
    
    return result;
}

/**
 * @brief 放置方块
 * @param world 世界
 * @param hit 射线命中结果
 * @param blockId 方块ID
 * @return 是否成功放置
 */
bool BlockInteraction::placeBlock(
    world::World& world,
    const RayHit& hit,
    u8 blockId) {
    
    if (!hit.hit) return false;
    
    glm::vec3 placePos = hit.position + hit.normal * 0.5f;
    i32 worldX = static_cast<i32>(std::floor(placePos.x));
    i32 worldY = static_cast<i32>(std::floor(placePos.y));
    i32 worldZ = static_cast<i32>(std::floor(placePos.z));
    
    i32 chunkX = worldX >> 4;
    i32 chunkZ = worldZ >> 4;
    u8 localX = static_cast<u8>(worldX & 0xF);
    u8 localY = static_cast<u8>(worldY);
    u8 localZ = static_cast<u8>(worldZ & 0xF);
    
    if (localY < 0 || localY >= 16) return false;
    
    auto* chunk = world.getChunk(chunkX, chunkZ);
    if (!chunk) {
        auto chunkResult = world.loadChunk(chunkX, chunkZ);
        if (chunkResult) {
            chunk = *chunkResult;
        } else {
            NVE_CORE_ERROR("Failed to load chunk ({}, {}): {}", chunkX, chunkZ, static_cast<int>(chunkResult.error()));
            return false;
        }
    }
    
    chunk->setBlockId(localX, localY, localZ, blockId);
    return true;
}

/**
 * @brief 破坏方块
 * @param world 世界
 * @param hit 射线命中结果
 * @return 是否成功破坏
 */
bool BlockInteraction::breakBlock(
    world::World& world,
    const RayHit& hit) {
    
    if (!hit.hit) return false;
    
    auto* chunk = world.getChunk(hit.chunkX, hit.chunkZ);
    if (!chunk) return false;
    
    chunk->setBlockId(hit.blockX, hit.blockY, hit.blockZ, 0);
    return true;
}

} // namespace nve::game
