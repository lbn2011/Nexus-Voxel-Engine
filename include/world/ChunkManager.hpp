#pragma once

#include "core/IntrusivePtr.hpp"
#include "world/Chunk.hpp"
#include "world/World.hpp"
#include "world/WorldGenerator.hpp"
#include "renderer/ChunkMeshBuilder.hpp"
#include "core/TaskSystem.hpp"
#include "core/ConfigManager.hpp"
#include "rhi/IRHI.hpp"
#include <unordered_map>
#include <mutex>
#include <vector>
#include <future>

namespace nve {
namespace world {

struct ChunkTaskData {
    i32 x;
    i32 z;
    nve::core::IntrusivePtr<Chunk> chunk;
    bool generated;
    bool meshed;
    renderer::ChunkMesh combinedMesh;
    std::mutex mutex;
    ChunkTaskData(i32 x_, i32 z_, nve::core::IntrusivePtr<Chunk> chunk_) : x(x_), z(z_), chunk(std::move(chunk_)), generated(false), meshed(false) {}
};

// LRU 缓存实现
template<typename K, typename V>
class LRUCache {
public:
    LRUCache(size_t capacity) : capacity_(capacity) {}

    void put(const K& key, const V& value) {
        std::lock_guard<std::mutex> lock(mutex_);

        // 如果键已存在，更新值并移到链表头部
        auto it = keyToNode_.find(key);
        if (it != keyToNode_.end()) {
            list_.erase(it->second);
            keyToNode_.erase(it);
        }

        // 如果缓存已满，移除最不常用的项
        if (list_.size() >= capacity_) {
            auto last = list_.back();
            keyToNode_.erase(last.first);
            list_.pop_back();
        }

        // 添加新项到链表头部
        list_.push_front({key, value});
        keyToNode_[key] = list_.begin();
    }

    nve::Optional<V> get(const K& key) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto it = keyToNode_.find(key);
        if (it == keyToNode_.end()) {
            return std::nullopt;
        }

        // 移到链表头部表示最近使用
        list_.splice(list_.begin(), list_, it->second);
        return it->second->second;
    }

    bool contains(const K& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        return keyToNode_.contains(key);
    }

    void remove(const K& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = keyToNode_.find(key);
        if (it != keyToNode_.end()) {
            list_.erase(it->second);
            keyToNode_.erase(it);
        }
    }

    size_t size() {
        std::lock_guard<std::mutex> lock(mutex_);
        return list_.size();
    }
    
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return list_.size();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        list_.clear();
        keyToNode_.clear();
    }

private:
    size_t capacity_;
    std::list<std::pair<K, V>> list_; // 最近使用的在头部，最不使用的在尾部
    std::unordered_map<K, typename std::list<std::pair<K, V>>::iterator> keyToNode_;
    std::mutex mutex_;
};

class ChunkManager {
private:
    World& world_;
    WorldGenerator& worldGenerator_;
    renderer::ChunkMeshBuilder& meshBuilder_;
    i32 viewDistance_;
    size_t cacheCapacity_;
    std::unique_ptr<LRUCache<i64, std::pair<nve::rhi::Buffer, nve::rhi::Buffer>>> chunkBuffers_;
    std::unordered_map<i64, u32> chunkIndexCounts_;
    std::unordered_map<i64, std::shared_ptr<ChunkTaskData>> chunkTaskDataMap_;
    mutable std::mutex chunkTaskDataMutex_;

public:
    ChunkManager(World& world, WorldGenerator& worldGenerator, renderer::ChunkMeshBuilder& meshBuilder);
    ~ChunkManager();

    void initialize();
    void update(const glm::vec3& playerPosition);
    void processChunkMeshing();
    void collectRenderData(std::vector<renderer::BlockVertex>& batchVertices, std::vector<u32>& batchIndices, int& renderedChunks);
    void cleanup(nve::rhi::IRHI& rhi);

    size_t getLoadedChunksCount() const;
    i32 getViewDistance() const;
    void setViewDistance(i32 viewDistance, nve::rhi::IRHI* rhi = nullptr);
};

} // namespace world
} // namespace nve
