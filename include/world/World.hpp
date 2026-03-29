#pragma once

#include "core/Types.hpp"
#include "world/Chunk.hpp"
#include <unordered_map>
#include <memory>

namespace nve::world {

class World {
public:
    World();

    Chunk* getChunk(i32 chunkX, i32 chunkZ);
    Chunk* loadChunk(i32 chunkX, i32 chunkZ);
    void unloadChunk(i32 chunkX, i32 chunkZ);

    [[nodiscard]] u8 getBlockId(i32 worldX, i32 worldY, i32 worldZ) const;
    void setBlockId(i32 worldX, i32 worldY, i32 worldZ, u8 id);

private:
    static constexpr i32 worldToChunkCoord(i32 worldCoord) noexcept {
        return worldCoord >> 4;
    }

    static constexpr i32 worldToLocalCoord(i32 worldCoord) noexcept {
        return worldCoord & 0xF;
    }

    struct ChunkKey {
        i32 x;
        i32 z;

        bool operator==(const ChunkKey& other) const noexcept {
            return x == other.x && z == other.z;
        }
    };

    struct ChunkKeyHash {
        size_t operator()(const ChunkKey& key) const noexcept {
            return (static_cast<u64>(key.x) << 32) | static_cast<u32>(key.z);
        }
    };

    std::unordered_map<ChunkKey, UniquePtr<Chunk>, ChunkKeyHash> m_chunks;
};

} // namespace nve::world
