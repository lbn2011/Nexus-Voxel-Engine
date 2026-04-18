#include "world/ChunkManager.hpp"
#include "core/LogManager.hpp"
#include "rhi/IRHI.hpp"
#include <glm/glm.hpp>

namespace nve {
namespace world {

ChunkManager::ChunkManager(World& world, WorldGenerator& worldGenerator, renderer::ChunkMeshBuilder& meshBuilder)
    : world_(world),
      worldGenerator_(worldGenerator),
      meshBuilder_(meshBuilder),
      viewDistance_(0),
      cacheCapacity_(0) {
}

ChunkManager::~ChunkManager() {
}

void ChunkManager::initialize() {
    // 从配置中获取视距
    viewDistance_ = ConfigManager::getInstance().getInt("render.view_distance", 2);
    // 计算缓存容量：(2 * viewDistance + 1)^2 * 2 (每个区块两个缓冲区：顶点和索引)
    cacheCapacity_ = (2 * viewDistance_ + 1) * (2 * viewDistance_ + 1) * 2;
    // 直接初始化 chunkBuffers_
    chunkBuffers_ = std::make_unique<LRUCache<i64, std::pair<nve::rhi::Buffer, nve::rhi::Buffer>>>(cacheCapacity_);

    NVE_CORE_INFO("Initialized ChunkManager with view distance: {}", viewDistance_);
    NVE_CORE_INFO("Initialized LRU cache with capacity: {}", cacheCapacity_);

    // 初始加载区块
    NVE_CORE_INFO("Starting world generation with view distance {}", viewDistance_);
    std::vector<std::future<void>> initialGenerationFutures;

    for (i32 x = -viewDistance_; x <= viewDistance_; x++) {
        for (i32 z = -viewDistance_; z <= viewDistance_; z++) {
            NVE_CORE_INFO("Loading chunk ({}, {})", x, z);
            auto chunkResult = world_.loadChunk(x, z);
            Chunk* chunk = nullptr;
            if (chunkResult) {
                chunk = *chunkResult;
            } else {
                NVE_CORE_ERROR("Failed to load chunk ({}, {}): {}", x, z, static_cast<int>(chunkResult.error()));
                continue;
            }

            i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
            {
                std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
                chunkTaskDataMap_[key] = std::make_unique<ChunkTaskData>(x, z, chunk);
            }

            auto task = [&worldGenerator = worldGenerator_, x, z, key, &chunkTaskDataMap = chunkTaskDataMap_, &chunkTaskDataMutex = chunkTaskDataMutex_]() {
                ChunkTaskData* taskData = nullptr;
                {
                    std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                    auto it = chunkTaskDataMap.find(key);
                    if (it != chunkTaskDataMap.end()) {
                        taskData = it->second.get();
                    }
                }

                if (taskData && taskData->chunk) {
                    for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                        ChunkSection* section = taskData->chunk->getSection(sectionY);
                        if (section) {
                            worldGenerator.generateSection(*section, x, static_cast<i32>(sectionY), z);
                        }
                    }

                    // 设置生成标志
                    {
                        std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                        auto it = chunkTaskDataMap.find(key);
                        if (it != chunkTaskDataMap.end()) {
                            std::lock_guard<std::mutex> taskLock(it->second->mutex);
                            it->second->generated = true;
                        }
                    }
                }
            };

            initialGenerationFutures.push_back(TaskSystem::getInstance().submit(task));
        }
    }

    // 等待初始生成完成
    for (auto& future : initialGenerationFutures) {
        future.wait();
    }
    NVE_CORE_INFO("World generated!");
}

void ChunkManager::update(const glm::vec3& playerPosition) {
    i32 playerChunkX = static_cast<i32>(playerPosition.x) >> 4;
    i32 playerChunkZ = static_cast<i32>(playerPosition.z) >> 4;

    // 卸载超出视距的区块
    world_.unloadDistantChunks(playerChunkX, playerChunkZ, viewDistance_);

    for (i32 x = playerChunkX - viewDistance_; x <= playerChunkX + viewDistance_; x++) {
        for (i32 z = playerChunkZ - viewDistance_; z <= playerChunkZ + viewDistance_; z++) {
            i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
            Chunk* chunk = world_.getChunk(x, z);

            if (!chunk) {
                NVE_CORE_INFO("Loading new chunk ({}, {})", x, z);
                auto chunkResult = world_.loadChunk(x, z);
                if (chunkResult) {
                    // chunk is a shared_ptr now
                    auto sharedChunk = *chunkResult;
                    chunk = sharedChunk.get();

                    // Create task data holding shared_ptr to chunk to extend its lifetime while task runs
                    auto taskDataPtr = std::make_shared<ChunkTaskData>(x, z, sharedChunk);

                    {
                        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
                        chunkTaskDataMap_[key] = taskDataPtr;
                    }

                    // Pack needed data to avoid locking the map inside the task and to avoid repeated lookups.
                    auto taskDataForTask = taskDataPtr; // shared_ptr copy

                    auto task = [taskDataForTask = std::move(taskDataForTask), &worldGenerator = worldGenerator_, x, z]() mutable {
                        // If chunk expired or null, skip
                        if (!taskDataForTask || !taskDataForTask->chunk) {
                            return;
                        }

                        // Generate all sections; access chunk via shared_ptr
                        for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                            ChunkSection* section = taskDataForTask->chunk->getSection(sectionY);
                            if (section) {
                                worldGenerator.generateSection(*section, x, static_cast<i32>(sectionY), z);
                            }
                        }

                        {
                            std::lock_guard<std::mutex> lock(taskDataForTask->mutex);
                            taskDataForTask->generated = true;
                        }
                    };

                    TaskSystem::getInstance().submit(task);
                } else {
                    NVE_CORE_ERROR("Failed to load chunk ({}, {}): {}", x, z, static_cast<int>(chunkResult.error()));
                    continue;
                }
            } else {
                // chunk exists; get shared_ptr from world and create task data if missing
                auto sharedChunk = world_.getChunk(x, z);
                std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
                if (!chunkTaskDataMap_.contains(key)) {
                    chunkTaskDataMap_[key] = std::make_shared<ChunkTaskData>(x, z, sharedChunk);
                }
            }
        }
    }

    // 清理已卸载区块的任务数据
    std::vector<i64> keysToRemove;
    {
        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
        for (const auto& [key, taskData] : chunkTaskDataMap_) {
            i32 x = static_cast<i32>(key >> 32);
            i32 z = static_cast<i32>(key & 0xFFFFFFFF);
            auto chunkPtr = world_.getChunk(x, z);
            if (!chunkPtr) {
                keysToRemove.push_back(key);
            }
        }

        for (i64 key : keysToRemove) {
            chunkTaskDataMap_.erase(key);
            // 同时从缓存中移除
            chunkBuffers_->remove(key);
            chunkIndexCounts_.erase(key);
        }
    }

    // 处理区块网格构建
    processChunkMeshing();
}

void ChunkManager::processChunkMeshing() {
    // 使用临时列表存储需要处理的任务数据，避免在遍历过程中修改原映射
    std::vector<ChunkTaskData*> tasksToProcess;
    
    {        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
        for (auto& [key, taskData] : chunkTaskDataMap_) {
            std::lock_guard<std::mutex> taskLock(taskData->mutex);
            if (taskData->generated && !taskData->meshed) {
                tasksToProcess.push_back(taskData.get());
                // 标记为正在处理，避免重复创建任务
                taskData->meshed = true;
            }
        }
    }
    
    // 提交网格构建任务
    for (auto taskData : tasksToProcess) {
        auto meshTask = [taskData, &meshBuilder = meshBuilder_]() {
            renderer::ChunkMesh combinedMesh;
            glm::vec3 chunkOffset(static_cast<float>(taskData->x * 16), 0.0f, static_cast<float>(taskData->z * 16));

            for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                ChunkSection* section = taskData->chunk->getSection(sectionY);
                if (section) {
                    auto sectionMesh = meshBuilder.buildMesh(*section);
                    glm::vec3 sectionOffset = chunkOffset + glm::vec3(0.0f, static_cast<float>(sectionY * ChunkSection::SIZE_Y), 0.0f);
                    for (auto& vertex : sectionMesh.vertices) {
                        vertex.position += sectionOffset;
                    }
                    u32 indexOffset = static_cast<u32>(combinedMesh.vertices.size());
                    combinedMesh.vertices.insert(combinedMesh.vertices.end(), sectionMesh.vertices.begin(), sectionMesh.vertices.end());
                    for (auto idx : sectionMesh.indices) {
                        combinedMesh.indices.push_back(idx + indexOffset);
                    }
                }
            }

            {
                std::lock_guard<std::mutex> lock(taskData->mutex);
                taskData->combinedMesh = std::move(combinedMesh);
            }
        };

        TaskSystem::getInstance().submit(meshTask);
    }
}

void ChunkManager::collectRenderData(std::vector<renderer::BlockVertex>& batchVertices, std::vector<u32>& batchIndices, int& renderedChunks) {
    // 收集渲染数据
    std::vector<ChunkTaskData*> meshedChunks;
    
    // 首先收集所有已构建网格的区块，避免在遍历过程中持有锁
    {        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
        for (const auto& [key, taskData] : chunkTaskDataMap_) {
            std::lock_guard<std::mutex> taskLock(taskData->mutex);
            if (taskData->meshed && !taskData->combinedMesh.vertices.empty()) {
                meshedChunks.push_back(taskData.get());
            }
        }
    }
    
    // 然后收集渲染数据
    for (auto taskData : meshedChunks) {
        std::lock_guard<std::mutex> lock(taskData->mutex);
        if (taskData->meshed && !taskData->combinedMesh.vertices.empty()) {
            u32 vertexOffset = static_cast<u32>(batchVertices.size());
            batchVertices.insert(batchVertices.end(), taskData->combinedMesh.vertices.begin(), taskData->combinedMesh.vertices.end());
            for (u32 idx : taskData->combinedMesh.indices) {
                batchIndices.push_back(idx + vertexOffset);
            }
            renderedChunks++;
        }
    }
}

void ChunkManager::cleanup(nve::rhi::IRHI& rhi) {
    // 清理 LRU 缓存中的缓冲区
    // 从 chunkTaskDataMap_ 中获取所有键，确保所有缓冲区都被清理
    std::vector<i64> keys;
    {
        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
        for (const auto& [key, taskData] : chunkTaskDataMap_) {
            keys.push_back(key);
        }
    }
    
    for (i64 key : keys) {
        auto bufferOpt = chunkBuffers_->get(key);
        if (bufferOpt) {
            rhi.destroyBuffer(bufferOpt->first);
            rhi.destroyBuffer(bufferOpt->second);
        }
    }
    chunkBuffers_->clear();
}

size_t ChunkManager::getLoadedChunksCount() const {
    std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
    return chunkTaskDataMap_.size();
}

i32 ChunkManager::getViewDistance() const {
    return viewDistance_;
}

void ChunkManager::setViewDistance(i32 viewDistance, nve::rhi::IRHI* rhi) {
    viewDistance_ = viewDistance;
    // 重新计算缓存容量
    cacheCapacity_ = (2 * viewDistance_ + 1) * (2 * viewDistance_ + 1) * 2;
    
    // 清理旧缓存中的缓冲区
    if (rhi) {
        std::vector<i64> keys;
        {
            std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
            for (const auto& [key, taskData] : chunkTaskDataMap_) {
                keys.push_back(key);
            }
        }
        
        for (i64 key : keys) {
            auto bufferOpt = chunkBuffers_->get(key);
            if (bufferOpt) {
                rhi->destroyBuffer(bufferOpt->first);
                rhi->destroyBuffer(bufferOpt->second);
            }
        }
    }
    
    // 重新创建缓存
    chunkBuffers_ = std::make_unique<LRUCache<i64, std::pair<nve::rhi::Buffer, nve::rhi::Buffer>>>(cacheCapacity_);
    NVE_CORE_INFO("Updated ChunkManager view distance to: {}", viewDistance_);
    NVE_CORE_INFO("Updated LRU cache capacity to: {}", cacheCapacity_);
}

} // namespace world
} // namespace nve
