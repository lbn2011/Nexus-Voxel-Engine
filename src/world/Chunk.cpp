#include "world/Chunk.hpp"
#include "core/LogManager.hpp"

namespace nve::world {

/**
 * @brief Chunk 构造函数
 * @param x 区块 X 坐标
 * @param z 区块 Z 坐标
 */
Chunk::Chunk(i32 x, i32 z) : m_chunkX(x), m_chunkZ(z) {
    NVE_CORE_INFO("Creating chunk at ({}, {})", x, z);
    for (auto& section : m_sections) {
        section = std::make_unique<ChunkSection>();
    }
    NVE_CORE_INFO("Chunk at ({}, {}) created with {} sections", x, z, SECTION_COUNT);
}

/**
 * @brief 获取区块分段
 * @param sectionY 分段 Y 坐标
 * @return 区块分段
 */
ChunkSection* Chunk::getSection(u32 sectionY) {
    if (sectionY >= SECTION_COUNT) {
        NVE_CORE_WARN("Attempt to get section {} out of bounds (max: {}) for chunk ({}, {})", 
            sectionY, SECTION_COUNT - 1, m_chunkX, m_chunkZ);
        return nullptr;
    }
    // 移除高频调用的调试日志
    // NVE_CORE_DEBUG("Getting section {} for chunk ({}, {})", sectionY, m_chunkX, m_chunkZ);
    return m_sections[sectionY].get();
}

/**
 * @brief 获取区块分段（常量版本）
 * @param sectionY 分段 Y 坐标
 * @return 区块分段
 */
const ChunkSection* Chunk::getSection(u32 sectionY) const {
    if (sectionY >= SECTION_COUNT) {
        NVE_CORE_WARN("Attempt to get section {} out of bounds (max: {}) for chunk ({}, {})", 
            sectionY, SECTION_COUNT - 1, m_chunkX, m_chunkZ);
        return nullptr;
    }
    // 移除高频调用的调试日志
    // NVE_CORE_DEBUG("Getting section {} for chunk ({}, {})", sectionY, m_chunkX, m_chunkZ);
    return m_sections[sectionY].get();
}

/**
 * @brief 获取方块 ID
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @return 方块 ID
 */
u8 Chunk::getBlockId(i32 x, i32 y, i32 z) const {
    if (x < 0 || x >= CHUNK_WIDTH || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_WIDTH) {
        NVE_CORE_WARN("Attempt to get block at out of bounds position ({}, {}, {}) in chunk ({}, {})", 
            x, y, z, m_chunkX, m_chunkZ);
        return 0;
    }
    u32 sectionY = y / ChunkSection::SIZE_Y;
    u32 localY = y % ChunkSection::SIZE_Y;
    u8 blockId = m_sections[sectionY]->getBlockId(static_cast<u8>(x), static_cast<u8>(localY), static_cast<u8>(z));
    // 移除高频调用的调试日志
    // NVE_CORE_DEBUG("Getting block at ({}, {}, {}) in chunk ({}, {}): block ID = {}", 
    //     x, y, z, m_chunkX, m_chunkZ, blockId);
    return blockId;
}

/**
 * @brief 设置方块 ID
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @param id 方块 ID
 */
void Chunk::setBlockId(i32 x, i32 y, i32 z, u8 id) {
    if (x < 0 || x >= CHUNK_WIDTH || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_WIDTH) {
        NVE_CORE_WARN("Attempt to set block at out of bounds position ({}, {}, {}) in chunk ({}, {})", 
            x, y, z, m_chunkX, m_chunkZ);
        return;
    }
    u32 sectionY = y / ChunkSection::SIZE_Y;
    u32 localY = y % ChunkSection::SIZE_Y;
    m_sections[sectionY]->setBlockId(static_cast<u8>(x), static_cast<u8>(localY), static_cast<u8>(z), id);
    // 将 INFO 级别日志改为 DEBUG 级别
    NVE_CORE_DEBUG("Setting block at ({}, {}, {}) in chunk ({}, {}) to ID = {}", 
        x, y, z, m_chunkX, m_chunkZ, id);
}

} // namespace nve::world
