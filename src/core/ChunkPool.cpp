#include "core/ChunkPool.hpp"
#include "core/LogManager.hpp"

namespace nve::core {

thread_local std::vector<nve::world::Chunk*> ChunkPool::localPool_;

ChunkPool::ChunkPool() {
    NVE_CORE_INFO("ChunkPool initialized");
}

ChunkPool::~ChunkPool() {
    for (auto chunk : globalPool_) {
        delete chunk;
    }
    for (auto chunk : localPool_) {
        delete chunk;
    }
    NVE_CORE_INFO("ChunkPool destroyed");
}

ChunkPool& ChunkPool::getInstance() {
    static ChunkPool instance;
    return instance;
}

IntrusivePtr<nve::world::Chunk> ChunkPool::acquire(i32 x, i32 z) {
    nve::world::Chunk* chunk = nullptr;

    if (!localPool_.empty()) {
        chunk = localPool_.back();
        localPool_.pop_back();
        chunk->resetForReuse(x, z);
    } else {
        std::lock_guard<std::mutex> lock(globalMutex_);
        if (!globalPool_.empty()) {
            chunk = globalPool_.back();
            globalPool_.pop_back();
            chunk->resetForReuse(x, z);
        } else {
            chunk = createChunk(x, z);
        }
    }

    return IntrusivePtr<nve::world::Chunk>(chunk);
}

void ChunkPool::release(nve::world::Chunk* chunk) {
    if (!chunk) {
        return;
    }

    if (localPool_.size() < kDefaultLocalPoolSize) {
        localPool_.push_back(chunk);
    } else {
        std::lock_guard<std::mutex> lock(globalMutex_);
        if (globalPool_.size() < kDefaultGlobalPoolSize) {
            globalPool_.push_back(chunk);
        } else {
            delete chunk;
        }
    }
}

nve::world::Chunk* ChunkPool::createChunk(i32 x, i32 z) {
    return new nve::world::Chunk(x, z);
}

} // namespace nve::core
