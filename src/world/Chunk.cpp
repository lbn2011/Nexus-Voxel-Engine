#include "world/Chunk.hpp"

namespace nve::world {

Chunk::Chunk(i32 x, i32 z) : m_chunkX(x), m_chunkZ(z) {
    for (auto& section : m_sections) {
        section = std::make_unique<ChunkSection>();
    }
}

ChunkSection* Chunk::getSection(u32 sectionY) {
    if (sectionY >= SECTION_COUNT) return nullptr;
    return m_sections[sectionY].get();
}

const ChunkSection* Chunk::getSection(u32 sectionY) const {
    if (sectionY >= SECTION_COUNT) return nullptr;
    return m_sections[sectionY].get();
}

u8 Chunk::getBlockId(i32 x, i32 y, i32 z) const {
    if (x < 0 || x >= CHUNK_WIDTH || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_WIDTH) {
        return 0;
    }
    u32 sectionY = y / ChunkSection::SIZE_Y;
    u32 localY = y % ChunkSection::SIZE_Y;
    return m_sections[sectionY]->getBlockId(static_cast<u8>(x), static_cast<u8>(localY), static_cast<u8>(z));
}

void Chunk::setBlockId(i32 x, i32 y, i32 z, u8 id) {
    if (x < 0 || x >= CHUNK_WIDTH || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_WIDTH) {
        return;
    }
    u32 sectionY = y / ChunkSection::SIZE_Y;
    u32 localY = y % ChunkSection::SIZE_Y;
    m_sections[sectionY]->setBlockId(static_cast<u8>(x), static_cast<u8>(localY), static_cast<u8>(z), id);
}

} // namespace nve::world
