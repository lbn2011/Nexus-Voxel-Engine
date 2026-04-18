#include "world/World.hpp"
#include "core/LogManager.hpp"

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
Chunk* World::getChunk(i32 chunkX, i32 chunkZ) {
    auto it = m_chunks.find({chunkX, chunkZ});
    if (it != m_chunks.end()) {
        // 移除高频调用的调试日志
        // NVE_CORE_DEBUG("Retrieved existing chunk at ({}, {})", chunkX, chunkZ);
        return it->second.get();
    }
    // 移除高频调用的调试日志
    // NVE_CORE_DEBUG("Chunk at ({}, {}) not found", chunkX, chunkZ);
    return nullptr;
}

/**
 * @brief 加载区块
 * @param chunkX 区块 X 坐标
 * @param chunkZ 区块 Z 坐标
 * @return 区块
 */
Result<Chunk*, WorldError> World::loadChunk(i32 chunkX, i32 chunkZ) {
    ChunkKey key = {chunkX, chunkZ};
    auto it = m_chunks.find(key);
    if (it != m_chunks.end()) {
        // 移除高频调用的调试日志
        // NVE_CORE_DEBUG("Chunk at ({}, {}) already loaded, returning existing chunk", chunkX, chunkZ);
        return it->second.get();
    }
    NVE_CORE_INFO("Loading new chunk at ({}, {})", chunkX, chunkZ);
    try {
        auto chunk = std::make_unique<Chunk>(chunkX, chunkZ);
        Chunk* ptr = chunk.get();
        m_chunks[key] = std::move(chunk);
        NVE_CORE_INFO("Chunk at ({}, {}) loaded successfully, total chunks: {}", chunkX, chunkZ, m_chunks.size());
        return ptr;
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
    
    // 遍历所有加载的区块
    for (const auto& [key, chunk] : m_chunks) {
        i32 chunkX = key.x;
        i32 chunkZ = key.z;
        
        // 计算区块与玩家的距离
        i32 distanceX = std::abs(chunkX - playerChunkX);
        i32 distanceZ = std::abs(chunkZ - playerChunkZ);
        
        // 如果距离超过视距，标记为卸载
        if (distanceX > viewDistance || distanceZ > viewDistance) {
            chunksToUnload.push_back(key);
        }
    }
    
    // 卸载标记的区块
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
        u8 blockId = it->second->getBlockId(localX, worldY, localZ);
        // 移除高频调用的调试日志
        // NVE_CORE_DEBUG("Getting block at world position ({}, {}, {}), chunk ({}, {}), local ({}, {}): block ID = {}", 
        //     worldX, worldY, worldZ, chunkX, chunkZ, localX, localZ, blockId);
        return blockId;
    }
    // 移除高频调用的调试日志
    // NVE_CORE_DEBUG("Chunk at ({}, {}) not found for block at ({}, {}, {}), returning air", 
    //     chunkX, chunkZ, worldX, worldY, worldZ);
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
        // 将 INFO 级别日志改为 DEBUG 级别
        NVE_CORE_DEBUG("Setting block at world position ({}, {}, {}), chunk ({}, {}), local ({}, {}) to ID = {}", 
            worldX, worldY, worldZ, chunkX, chunkZ, localX, localZ, id);
        it->second->setBlockId(localX, worldY, localZ, id);
    } else {
        NVE_CORE_WARN("Chunk at ({}, {}) not found for setting block at ({}, {}, {})", 
            chunkX, chunkZ, worldX, worldY, worldZ);
    }
}

} // namespace nve::world
