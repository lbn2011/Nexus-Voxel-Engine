#pragma once

#include "core/IntrusivePtr.hpp"
#include "world/Chunk.hpp"
#include <vector>
#include <mutex>
#include <memory>

namespace nve::core {

class ChunkPool {
public:
    static constexpr size_t kDefaultLocalPoolSize = 8;
    static constexpr size_t kDefaultGlobalPoolSize = 64;

    ChunkPool();
    ~ChunkPool();

    ChunkPool(const ChunkPool&) = delete;
    ChunkPool& operator=(const ChunkPool&) = delete;

    nve::core::IntrusivePtr<nve::world::Chunk> acquire(i32 x, i32 z);
    void release(nve::world::Chunk* chunk);

    static ChunkPool& getInstance();

private:
    thread_local static std::vector<nve::world::Chunk*> localPool_;
    std::vector<nve::world::Chunk*> globalPool_;
    std::mutex globalMutex_;

    nve::world::Chunk* createChunk(i32 x, i32 z);
};

} // namespace nve::core
