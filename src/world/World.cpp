#include "world/World.hpp"

namespace nve::world {

World::World() {
}

Chunk* World::getChunk(i32 chunkX, i32 chunkZ) {
    auto it = m_chunks.find({chunkX, chunkZ});
    if (it != m_chunks.end()) {
        return it->second.get();
    }
    return nullptr;
}

Chunk* World::loadChunk(i32 chunkX, i32 chunkZ) {
    ChunkKey key = {chunkX, chunkZ};
    auto it = m_chunks.find(key);
    if (it != m_chunks.end()) {
        return it->second.get();
    }
    auto chunk = std::make_unique<Chunk>(chunkX, chunkZ);
    Chunk* ptr = chunk.get();
    m_chunks[key] = std::move(chunk);
    return ptr;
}

void World::unloadChunk(i32 chunkX, i32 chunkZ) {
    m_chunks.erase({chunkX, chunkZ});
}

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

void World::setBlockId(i32 worldX, i32 worldY, i32 worldZ, u8 id) {
    i32 chunkX = worldToChunkCoord(worldX);
    i32 chunkZ = worldToChunkCoord(worldZ);
    i32 localX = worldToLocalCoord(worldX);
    i32 localZ = worldToLocalCoord(worldZ);
    
    auto it = m_chunks.find({chunkX, chunkZ});
    if (it != m_chunks.end()) {
        it->second->setBlockId(localX, worldY, localZ, id);
    }
}

} // namespace nve::world
