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
    viewDistance_ = ConfigManager::getInstance().getInt("render.view_distance", 2);
    cacheCapacity_ = (2 * viewDistance_ + 1) * (2 * viewDistance_ + 1) * 2;
    chunkBuffers_ = std::make_unique<LRUCache<i64, std::pair<nve::rhi::Buffer, nve::rhi::Buffer>>>(cacheCapacity_);

    NVE_CORE_INFO("Initialized ChunkManager with view distance: {}", viewDistance_);
    NVE_CORE_INFO("Initialized LRU cache with capacity: {}", cacheCapacity_);

    NVE_CORE_INFO("Starting world generation with view distance {}", viewDistance_);
    std::vector<std::future<void>> initialGenerationFutures;

    for (i32 x = -viewDistance_; x <= viewDistance_; x++) {
        for (i32 z = -viewDistance_; z <= viewDistance_; z++) {
            NVE_CORE_INFO("Loading chunk ({}, {})", x, z);
            auto chunkResult = world_.loadChunk(x, z);
            nve::core::IntrusivePtr<Chunk> chunk;
            if (chunkResult) {
                chunk = *chunkResult;
            } else {
                NVE_CORE_ERROR("Failed to load chunk ({}, {}): {}", x, z, static_cast<int>(chunkResult.error()));
                continue;
            }

            i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
            {
                std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
                chunkTaskDataMap_[key] = std::make_shared<ChunkTaskData>(x, z, chunk);
            }

            auto task = [&worldGenerator = worldGenerator_, x, z, key, &chunkTaskDataMap = chunkTaskDataMap_, &chunkTaskDataMutex = chunkTaskDataMutex_]() {
                std::shared_ptr<ChunkTaskData> taskData = nullptr;
                {
                    std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                    auto it = chunkTaskDataMap.find(key);
                    if (it != chunkTaskDataMap.end()) {
                        taskData = it->second;
                    }
                }

                if (taskData && taskData->chunk) {
                    for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                        ChunkSection* section = taskData->chunk->getSection(sectionY);
                        if (section) {
                            worldGenerator.generateSection(*section, x, static_cast<i32>(sectionY), z);
                        }
                    }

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

    for (auto& future : initialGenerationFutures) {
        future.wait();
    }
    NVE_CORE_INFO("World generated!");
}

void ChunkManager::update(const glm::vec3& playerPosition) {
    i32 playerChunkX = static_cast<i32>(playerPosition.x) >> 4;
    i32 playerChunkZ = static_cast<i32>(playerPosition.z) >> 4;

    world_.unloadDistantChunks(playerChunkX, playerChunkZ, viewDistance_);

    for (i32 x = playerChunkX - viewDistance_; x <= playerChunkX + viewDistance_; x++) {
        for (i32 z = playerChunkZ - viewDistance_; z <= playerChunkZ + viewDistance_; z++) {
            i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
            auto chunk = world_.getChunk(x, z);

            if (!chunk) {
                NVE_CORE_INFO("Loading new chunk ({}, {})", x, z);
                auto chunkResult = world_.loadChunk(x, z);
                if (chunkResult) {
                    auto intrusiveChunk = *chunkResult;

                    auto taskDataPtr = std::make_shared<ChunkTaskData>(x, z, intrusiveChunk);

                    {
                        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
                        chunkTaskDataMap_[key] = taskDataPtr;
                    }

                    auto taskDataForTask = taskDataPtr;

                    auto task = [taskDataForTask = std::move(taskDataForTask), &worldGenerator = worldGenerator_, x, z]() mutable {
                        if (!taskDataForTask || !taskDataForTask->chunk) {
                            return;
                        }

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
                std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
                if (!chunkTaskDataMap_.contains(key)) {
                    chunkTaskDataMap_[key] = std::make_shared<ChunkTaskData>(x, z, chunk);
                }
            }
        }
    }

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
            chunkBuffers_->remove(key);
            chunkIndexCounts_.erase(key);
        }
    }

    processChunkMeshing();
}

void ChunkManager::processChunkMeshing() {
    std::vector<ChunkTaskData*> tasksToProcess;
    
    {
        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
        for (auto& [key, taskData] : chunkTaskDataMap_) {
            std::lock_guard<std::mutex> taskLock(taskData->mutex);
            if (taskData->generated && !taskData->meshed) {
                tasksToProcess.push_back(taskData.get());
                taskData->meshed = true;
            }
        }
    }
    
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
    std::vector<ChunkTaskData*> meshedChunks;
    
    {
        std::lock_guard<std::mutex> lock(chunkTaskDataMutex_);
        for (const auto& [key, taskData] : chunkTaskDataMap_) {
            std::lock_guard<std::mutex> taskLock(taskData->mutex);
            if (taskData->meshed && !taskData->combinedMesh.vertices.empty()) {
                meshedChunks.push_back(taskData.get());
            }
        }
    }
    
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
    cacheCapacity_ = (2 * viewDistance_ + 1) * (2 * viewDistance_ + 1) * 2;
    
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
    
    chunkBuffers_ = std::make_unique<LRUCache<i64, std::pair<nve::rhi::Buffer, nve::rhi::Buffer>>>(cacheCapacity_);
    NVE_CORE_INFO("Updated ChunkManager view distance to: {}", viewDistance_);
    NVE_CORE_INFO("Updated LRU cache capacity to: {}", cacheCapacity_);
}

} // namespace world
} // namespace nve
