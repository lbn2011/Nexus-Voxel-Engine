#pragma once

#include "core/Types.hpp"
#include "world/ChunkSection.hpp"
#include <array>
#include <memory>
#include <atomic>

namespace nve::core {
class ChunkPool;
}

namespace nve::world {

class Chunk {
public:
    static constexpr u32 CHUNK_WIDTH = 16;
    static constexpr u32 CHUNK_HEIGHT = 384;
    static constexpr u32 SECTION_COUNT = CHUNK_HEIGHT / ChunkSection::SIZE_Y;

    Chunk(i32 x, i32 z);
    ~Chunk();

    [[nodiscard]] i32 getX() const noexcept { return m_chunkX; }
    [[nodiscard]] i32 getZ() const noexcept { return m_chunkZ; }

    [[nodiscard]] ChunkSection* getSection(u32 sectionY);
    [[nodiscard]] const ChunkSection* getSection(u32 sectionY) const;

    [[nodiscard]] u8 getBlockId(i32 x, i32 y, i32 z) const;
    void setBlockId(i32 x, i32 y, i32 z, u8 id);

    void retain() noexcept;
    void release() noexcept;

    void resetForReuse(i32 x, i32 z);

private:
    [[nodiscard]] ChunkSection* getValidSection(u32 sectionY);
    [[nodiscard]] const ChunkSection* getValidSection(u32 sectionY) const;

    i32 m_chunkX;
    i32 m_chunkZ;
    Array<UniquePtr<ChunkSection>, SECTION_COUNT> m_sections;
    
#ifdef NVE_INTRUSIVE_REFCOUNT_ATOMIC
    std::atomic<size_t> m_refCount;
#else
    size_t m_refCount;
#endif

    friend class nve::core::ChunkPool;
};

} // namespace nve::world
