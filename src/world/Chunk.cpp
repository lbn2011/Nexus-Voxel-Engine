#include "world/Chunk.hpp"
#include "core/LogManager.hpp"
#include "core/ChunkPool.hpp"

namespace nve::world {

/**
 * @brief Chunk 构造函数
 * @param x 区块 X 坐标
 * @param z 区块 Z 坐标
 */
Chunk::Chunk(i32 x, i32 z) : m_chunkX(x), m_chunkZ(z), m_refCount(0) {
    NVE_CORE_INFO("Creating chunk at ({}, {})", x, z);
    for (auto& section : m_sections) {
        section = std::make_unique<ChunkSection>();
    }
    NVE_CORE_INFO("Chunk at ({}, {}) created with {} sections", x, z, SECTION_COUNT);
}

Chunk::~Chunk() {
    NVE_CORE_INFO("Destroying chunk at ({}, {})", m_chunkX, m_chunkZ);
}

void Chunk::retain() noexcept {
#ifdef NVE_INTRUSIVE_REFCOUNT_ATOMIC
    m_refCount.fetch_add(1, std::memory_order_relaxed);
#else
    ++m_refCount;
#endif
}

void Chunk::release() noexcept {
    size_t newCount;
#ifdef NVE_INTRUSIVE_REFCOUNT_ATOMIC
    newCount = m_refCount.fetch_sub(1, std::memory_order_release) - 1;
    if (newCount == 0) {
        std::atomic_thread_fence(std::memory_order_acquire);
        nve::core::ChunkPool::getInstance().release(this);
    }
#else
    newCount = --m_refCount;
    if (newCount == 0) {
        nve::core::ChunkPool::getInstance().release(this);
    }
#endif
}

void Chunk::resetForReuse(i32 x, i32 z) {
    NVE_CORE_DEBUG("Resetting chunk for reuse at ({}, {})", x, z);
    m_chunkX = x;
    m_chunkZ = z;
    m_refCount = 0;
    
    for (auto& section : m_sections) {
        if (section) {
            section->clear();
        } else {
            section = std::make_unique<ChunkSection>();
        }
    }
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
    return m_sections[sectionY].get();
}

ChunkSection* Chunk::getValidSection(u32 sectionY) {
    if (sectionY >= SECTION_COUNT) {
        NVE_CORE_WARN("Attempt to get section {} out of bounds (max: {}) for chunk ({}, {})", 
            sectionY, SECTION_COUNT - 1, m_chunkX, m_chunkZ);
        return nullptr;
    }
    auto& section = m_sections[sectionY];
    if (!section) {
        NVE_CORE_ERROR("Chunk section at Y = {} is null in chunk ({}, {})", sectionY, m_chunkX, m_chunkZ);
        return nullptr;
    }
    return section.get();
}

const ChunkSection* Chunk::getValidSection(u32 sectionY) const {
    if (sectionY >= SECTION_COUNT) {
        NVE_CORE_WARN("Attempt to get section {} out of bounds (max: {}) for chunk ({}, {})", 
            sectionY, SECTION_COUNT - 1, m_chunkX, m_chunkZ);
        return nullptr;
    }
    const auto& section = m_sections[sectionY];
    if (!section) {
        NVE_CORE_ERROR("Chunk section at Y = {} is null in chunk ({}, {})", sectionY, m_chunkX, m_chunkZ);
        return nullptr;
    }
    return section.get();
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
    const auto* section = getValidSection(sectionY);
    if (!section) {
        return 0;
    }
    return section->getBlockId(static_cast<u8>(x), static_cast<u8>(localY), static_cast<u8>(z));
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
    auto* section = getValidSection(sectionY);
    if (!section) {
        return;
    }
    section->setBlockId(static_cast<u8>(x), static_cast<u8>(localY), static_cast<u8>(z), id);
    NVE_CORE_DEBUG("Setting block at ({}, {}, {}) in chunk ({}, {}) to ID = {}", 
        x, y, z, m_chunkX, m_chunkZ, id);
}

} // namespace nve::world
