#include "core/LogManager.hpp"
#include "core/TaskSystem.hpp"
#include "core/Registry.hpp"
#include "core/Utilities.hpp"
#include "core/ConfigManager.hpp"
#include "rhi/OpenGLRHI.hpp"
#include "world/World.hpp"
#include "world/WorldGenerator.hpp"
#include "ecs/Entity.hpp"
#include "ecs/Component.hpp"
#include "ecs/System.hpp"
#include "ecs/Components.hpp"
#include "input/InputManager.hpp"
#include "game/CameraSystem.hpp"
#include "renderer/ChunkMeshBuilder.hpp"
#include "renderer/FrustumCulling.hpp"
#include "game/BlockInteraction.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <filesystem>
#include <mutex>
#include <future>
#include <signal.h>
#include <stdexcept>

// 全局异常处理器
void globalExceptionHandler() {
    try {
        throw;
    } catch (const std::exception& e) {
        // 直接使用 spdlog 记录错误
        auto logger = spdlog::get("core");
        if (logger) {
            logger->error("Unhandled exception: {}", e.what());
        }
    } catch (...) {
        auto logger = spdlog::get("core");
        if (logger) {
            logger->error("Unhandled unknown exception");
        }
    }
    
    // 关闭日志系统
    spdlog::shutdown();
    std::abort();
}

// 信号处理器
void signalHandler(int signal) {
    // 直接使用 spdlog 记录错误
    auto logger = spdlog::get("core");
    if (logger) {
        logger->error("Received signal: {}", signal);
    }
    
    // 关闭日志系统
    spdlog::shutdown();
    std::abort();
}

struct BlockDef {
    nve::String name;
    glm::vec3 color;
    BlockDef(const nve::String& n, const glm::vec3& c) : name(n), color(c) {}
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

int main(int argc, char* argv[]) {
    // 设置全局异常处理器
    std::set_terminate(globalExceptionHandler);
    
    // 设置信号处理器
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    signal(SIGSEGV, signalHandler);
    signal(SIGFPE, signalHandler);
    signal(SIGILL, signalHandler);

    using namespace nve;
    using namespace nve::rhi;
    using namespace nve::world;
    using namespace nve::renderer;

    struct ChunkTaskData {
        i32 x;
        i32 z;
        Chunk* chunk;
        bool generated;
        bool meshed;
        ChunkMesh combinedMesh;
        std::mutex mutex;
        ChunkTaskData(i32 x_, i32 z_, Chunk* chunk_) : x(x_), z(z_), chunk(chunk_), generated(false), meshed(false) {}
    };

    LogManager::getInstance().initialize(argv[0]);

    NVE_CORE_INFO("========================================");
    NVE_CORE_INFO("Nexus Voxel Engine");
    NVE_CORE_INFO("A next-generation, high-performance, moddable C++ voxel engine.");
    NVE_CORE_INFO("========================================");
    NVE_CORE_INFO("Engine starting (Phase 2)...");

    // 初始化配置管理器
    if (!ConfigManager::getInstance().initialize()) {
        NVE_CORE_ERROR("Failed to initialize ConfigManager, using default values");
    }

    TaskSystem::getInstance().initialize();

    Registry<BlockDef> blockRegistry;
    blockRegistry.registerResource(ResourceID("nve", "air"), BlockDef("Air", glm::vec3(0.0f, 0.0f, 0.0f)));
    blockRegistry.registerResource(ResourceID("nve", "stone"), BlockDef("Stone", glm::vec3(0.6f, 0.6f, 0.6f)));
    blockRegistry.registerResource(ResourceID("nve", "dirt"), BlockDef("Dirt", glm::vec3(0.5f, 0.35f, 0.2f)));
    blockRegistry.registerResource(ResourceID("nve", "grass"), BlockDef("Grass", glm::vec3(0.2f, 0.7f, 0.2f)));
    blockRegistry.registerResource(ResourceID("nve", "sand"), BlockDef("Sand", glm::vec3(0.9f, 0.85f, 0.6f)));
    NVE_CORE_INFO("Registry system: Registered {} blocks", blockRegistry.size());

    // 窗口配置
    auto& config = ConfigManager::getInstance();
    i32 windowWidth = config.getInt("window.width", 1280);
    i32 windowHeight = config.getInt("window.height", 720);
    String windowTitle = config.getString("window.title", "Nexus Voxel Engine - Phase 2");

    RHIConfig rhiConfig;
    rhiConfig.windowWidth = windowWidth;
    rhiConfig.windowHeight = windowHeight;
    rhiConfig.windowTitle = windowTitle;

    OpenGLRHI rhi;
    auto& inputManager = input::InputManager::getInstance();
    try {
        if (!rhi.initialize(rhiConfig)) {
            throw std::runtime_error("Failed to initialize RHI!");
        }

        // 获取可执行文件所在目录
        std::filesystem::path exePath = std::filesystem::canonical(std::filesystem::path(argv[0])).parent_path();
        std::filesystem::path assetsDir = exePath / "assets" / "shaders";
        String vertexShaderPath = (assetsDir / "voxel_pipeline.vert").string();
        String fragmentShaderPath = (assetsDir / "voxel_pipeline.frag").string();
        
        NVE_CORE_INFO("Loading vertex shader from: {}", vertexShaderPath);
        String vertexShaderSource;
        try {
            vertexShaderSource = readFileToString(vertexShaderPath);
        } catch (const std::exception& e) {
            NVE_CORE_ERROR("Failed to load vertex shader: {}", e.what());
            throw std::runtime_error("Failed to load vertex shader!");
        }
        
        NVE_CORE_INFO("Loading fragment shader from: {}", fragmentShaderPath);
        String fragmentShaderSource;
        try {
            fragmentShaderSource = readFileToString(fragmentShaderPath);
        } catch (const std::exception& e) {
            NVE_CORE_ERROR("Failed to load fragment shader: {}", e.what());
            throw std::runtime_error("Failed to load fragment shader!");
        }
        
        PipelineDesc pipelineDesc;
        pipelineDesc.vertexShaderSource = vertexShaderSource;
        pipelineDesc.fragmentShaderSource = fragmentShaderSource;
        pipelineDesc.debugName = "voxel_pipeline";
        auto pipelineResult = rhi.createPipeline(pipelineDesc);
        if (!pipelineResult) {
            throw std::runtime_error("Failed to create pipeline!");
        }
        auto pipeline = *pipelineResult;

        ecs::EntityManager entityManager;
        ecs::ComponentManager componentManager;
        ecs::SystemManager systemManager;

        componentManager.registerComponent<ecs::TransformComponent>();
        componentManager.registerComponent<ecs::CameraComponent>();
        componentManager.registerComponent<ecs::PhysicsComponent>();
        componentManager.registerComponent<ecs::AABBComponent>();
        componentManager.registerComponent<ecs::NameComponent>();

        // 玩家配置
        glm::vec3 playerSpawnPosition = glm::vec3(
            config.getFloat("player.spawn.x", 0.0f),
            config.getFloat("player.spawn.y", 20.0f),
            config.getFloat("player.spawn.z", 0.0f)
        );
        float cameraInitialPitch = config.getFloat("camera.initial_pitch", -45.0f); // Look down at the ground
        float cameraMovementSpeed = config.getFloat("camera.movement_speed", 10.0f);
        float cameraMouseSensitivity = config.getFloat("camera.mouse_sensitivity", 0.002f);
        String playerName = config.getString("player.name", "Player");

        ecs::Entity playerEntity = entityManager.createEntity();
        componentManager.addComponent(playerEntity, ecs::TransformComponent(playerSpawnPosition));
        auto cameraComp = ecs::CameraComponent();
        cameraComp.pitch = cameraInitialPitch;
        cameraComp.updateVectors();
        componentManager.addComponent(playerEntity, cameraComp);
        componentManager.addComponent(playerEntity, ecs::NameComponent(playerName));

        systemManager.registerSystem<nve::game::CameraSystem>();
        auto cameraSystem = systemManager.getSystem<nve::game::CameraSystem>();
        if (cameraSystem) {
            cameraSystem->setMovementSpeed(cameraMovementSpeed);
            cameraSystem->setMouseSensitivity(cameraMouseSensitivity);
        }

        inputManager.initialize(static_cast<GLFWwindow*>(rhi.getNativeWindow()));

        World world;
        WorldGenerator worldGenerator;
        // 世界生成配置
        u64 worldSeed = config.getInt("world.seed", 12345);
        worldGenerator.setSeed(worldSeed);

        renderer::ChunkMeshBuilder meshBuilder;
        renderer::Frustum frustum;
        nve::game::BlockInteraction blockInteraction;

        // 区块配置
        i32 viewDistance = config.getInt("render.view_distance", 2);
        // 计算缓存容量：(2 * viewDistance + 1)^2 * 2 (每个区块两个缓冲区：顶点和索引)
        const size_t cacheCapacity = (2 * viewDistance + 1) * (2 * viewDistance + 1) * 2;
        LRUCache<i64, std::pair<Buffer, Buffer>> chunkBuffers(cacheCapacity);
        std::unordered_map<i64, u32> chunkIndexCounts;
        std::unordered_map<i64, std::unique_ptr<ChunkTaskData>> chunkTaskDataMap;
        std::mutex chunkTaskDataMutex;

        NVE_CORE_INFO("Initialized LRU cache with capacity: {}", cacheCapacity);
        NVE_CORE_INFO("Starting world generation with view distance {}", viewDistance);
        std::vector<std::future<void>> initialGenerationFutures;
        
        for (i32 x = -viewDistance; x <= viewDistance; x++) {
            for (i32 z = -viewDistance; z <= viewDistance; z++) {
                NVE_CORE_INFO("Loading chunk ({}, {})", x, z);
                Chunk* chunk = world.loadChunk(x, z);
                
                i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
                {
                    std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                    chunkTaskDataMap[key] = std::make_unique<ChunkTaskData>(x, z, chunk);
                }
                
                auto task = [&worldGenerator, x, z, key, chunk, &chunkTaskDataMap, &chunkTaskDataMutex]() {
                    for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                        ChunkSection* section = chunk->getSection(sectionY);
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
                };
                
                initialGenerationFutures.push_back(TaskSystem::getInstance().submit(task));
            }
        }
        
        // 等待初始生成完成
        for (auto& future : initialGenerationFutures) {
            future.wait();
        }
        NVE_CORE_INFO("World generated!");

        // 游戏配置
        bool showDebugUI = config.getBool("game.debug_ui", true);
        u8 selectedBlockId = static_cast<u8>(config.getInt("game.selected_block_id", 3)); // Grass block
        auto lastTime = std::chrono::high_resolution_clock::now();
        int frameCount = 0;
        auto lastFpsUpdate = std::chrono::high_resolution_clock::now();

        while (!rhi.shouldClose()) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;

            frameCount++;
            if (std::chrono::duration<float>(currentTime - lastFpsUpdate).count() >= 1.0f) {
                float fps = frameCount / std::chrono::duration<float>(currentTime - lastFpsUpdate).count();
                NVE_CORE_INFO("FPS: {:.1f}, Delta Time: {:.3f}ms", fps, deltaTime * 1000.0f);
                frameCount = 0;
                lastFpsUpdate = currentTime;
            }

            inputManager.update();

            if (inputManager.isKeyJustPressed(input::Key::Escape)) {
                bool cursorEnabled = !inputManager.isMouseCursorEnabled();
                inputManager.setMouseCursorMode(cursorEnabled);
                NVE_CORE_INFO("Cursor {}abled", cursorEnabled ? "en" : "dis");
            }
            if (inputManager.isKeyJustPressed(input::Key::F3)) {
                showDebugUI = !showDebugUI;
                NVE_CORE_INFO("Debug UI {}", showDebugUI ? "enabled" : "disabled");
            }

            systemManager.update(deltaTime, entityManager, componentManager);

            auto playerTransform = componentManager.getComponent<ecs::TransformComponent>(playerEntity);
            auto playerCamera = componentManager.getComponent<ecs::CameraComponent>(playerEntity);
            glm::vec3 cameraPos = playerTransform->position;
            glm::vec3 cameraForward = playerCamera->front;

            // 每50帧记录一次玩家位置
            if (frameCount % 50 == 0) {
                NVE_CORE_INFO("Player position: ({:.1f}, {:.1f}, {:.1f}), looking at: ({:.1f}, {:.1f}, {:.1f})", 
                    cameraPos.x, cameraPos.y, cameraPos.z, 
                    cameraForward.x, cameraForward.y, cameraForward.z);
            }

            i32 playerChunkX = static_cast<i32>(cameraPos.x) >> 4;
            i32 playerChunkZ = static_cast<i32>(cameraPos.z) >> 4;

            // 卸载超出视距的区块
            world.unloadDistantChunks(playerChunkX, playerChunkZ, viewDistance);

            for (i32 x = playerChunkX - viewDistance; x <= playerChunkX + viewDistance; x++) {
                for (i32 z = playerChunkZ - viewDistance; z <= playerChunkZ + viewDistance; z++) {
                    i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
                    Chunk* chunk = world.getChunk(x, z);
                    
                    if (!chunk) {
                        NVE_CORE_INFO("Loading new chunk ({}, {})", x, z);
                        chunk = world.loadChunk(x, z);
                        
                        {
                            std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                            chunkTaskDataMap[key] = std::make_unique<ChunkTaskData>(x, z, chunk);
                        }
                        
                        auto task = [&worldGenerator, x, z, key, &chunkTaskDataMap, &chunkTaskDataMutex]() {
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
                                
                                {   
                                    std::lock_guard<std::mutex> lock(taskData->mutex);
                                    taskData->generated = true;
                                }
                            }
                        };
                        
                        TaskSystem::getInstance().submit(task);
                    } else {
                        // 检查是否需要创建任务数据
                        std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                        if (!chunkTaskDataMap.contains(key)) {
                            chunkTaskDataMap[key] = std::make_unique<ChunkTaskData>(x, z, chunk);
                        }
                    }
                }
            }
            
            // 清理已卸载区块的任务数据
            std::vector<i64> keysToRemove;
            {
                std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                for (const auto& [key, taskData] : chunkTaskDataMap) {
                    i32 x = static_cast<i32>(key >> 32);
                    i32 z = static_cast<i32>(key & 0xFFFFFFFF);
                    Chunk* chunk = world.getChunk(x, z);
                    if (!chunk) {
                        keysToRemove.push_back(key);
                    }
                }
                
                for (i64 key : keysToRemove) {
                    chunkTaskDataMap.erase(key);
                    // 同时从缓存中移除
                    chunkBuffers.remove(key);
                    chunkIndexCounts.erase(key);
                }
            }
            
            // 处理区块网格构建
            for (auto& [key, taskData] : chunkTaskDataMap) {
                std::lock_guard<std::mutex> lock(taskData->mutex);
                if (taskData->generated && !taskData->meshed) {
                    auto meshTask = [key, taskData = taskData.get(), &meshBuilder]() {
                        ChunkMesh combinedMesh;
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
                            taskData->meshed = true;
                        }
                    };
                    
                    TaskSystem::getInstance().submit(meshTask);
                }
            }

            glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraForward, playerCamera->up);
            float aspectRatio = static_cast<float>(rhi.getWindowWidth()) / static_cast<float>(rhi.getWindowHeight());
            glm::mat4 projection = glm::perspective(playerCamera->fov, aspectRatio, playerCamera->nearPlane, playerCamera->farPlane);
            frustum.update(projection * view);

            if (inputManager.isMouseButtonJustPressed(input::MouseButton::Left)) {
                NVE_CORE_INFO("Left mouse button pressed, attempting to break block");
                auto hit = blockInteraction.rayCast(world, cameraPos, cameraForward);
                if (hit.hit) {
                    NVE_CORE_INFO("Block hit at ({}, {}, {}), breaking block", hit.position.x, hit.position.y, hit.position.z);
                    blockInteraction.breakBlock(world, hit);
                    NVE_CORE_INFO("Block broken successfully");
                } else {
                    NVE_CORE_INFO("No block hit");
                }
            }
            if (inputManager.isMouseButtonJustPressed(input::MouseButton::Right)) {
                NVE_CORE_INFO("Right mouse button pressed, attempting to place block");
                auto hit = blockInteraction.rayCast(world, cameraPos, cameraForward);
                if (hit.hit) {
                    NVE_CORE_INFO("Block hit at ({}, {}, {}), placing block", hit.position.x, hit.position.y, hit.position.z);
                    blockInteraction.placeBlock(world, hit, selectedBlockId);
                    NVE_CORE_INFO("Block placed successfully");
                } else {
                    NVE_CORE_INFO("No block hit");
                }
            }

            rhi.beginFrame();

            rhi.bindPipeline(pipeline);
            rhi.setUniform("uLightDir", glm::vec3(0.5f, 1.0f, 0.3f));
            rhi.setUniform("uLightColor", glm::vec3(1.0f, 1.0f, 0.95f));
            rhi.setUniform("uProjection", projection);
            rhi.setUniform("uView", view);

            // 批处理渲染
            std::vector<renderer::BlockVertex> batchVertices;
            std::vector<u32> batchIndices;
            int renderedChunks = 0;
            
            // 先确保所有需要的区块都有任务数据
            for (i32 x = playerChunkX - viewDistance; x <= playerChunkX + viewDistance; x++) {
                for (i32 z = playerChunkZ - viewDistance; z <= playerChunkZ + viewDistance; z++) {
                    i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
                    Chunk* chunk = world.getChunk(x, z);
                    if (!chunk) continue;

                    // 确保任务数据存在
                    std::lock_guard<std::mutex> lock(chunkTaskDataMutex);
                    if (!chunkTaskDataMap.contains(key)) {
                        chunkTaskDataMap[key] = std::make_unique<ChunkTaskData>(x, z, chunk);
                    }
                }
            }
            
            // 处理区块网格构建
            for (auto& [key, taskData] : chunkTaskDataMap) {
                std::lock_guard<std::mutex> lock(taskData->mutex);
                if (taskData->generated && !taskData->meshed) {
                    auto meshTask = [key, taskData = taskData.get(), &meshBuilder]() {
                        ChunkMesh combinedMesh;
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
                            taskData->meshed = true;
                        }
                    };
                    
                    TaskSystem::getInstance().submit(meshTask);
                }
            }
            
            // 收集渲染数据
            for (i32 x = playerChunkX - viewDistance; x <= playerChunkX + viewDistance; x++) {
                for (i32 z = playerChunkZ - viewDistance; z <= playerChunkZ + viewDistance; z++) {
                    i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);
                    Chunk* chunk = world.getChunk(x, z);
                    if (!chunk) continue;

                    // 检查区块是否已经完成网格构建
                    auto taskDataIt = chunkTaskDataMap.find(key);
                    if (taskDataIt != chunkTaskDataMap.end()) {
                        auto& taskData = taskDataIt->second;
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
            }

            // 执行批处理渲染
            if (!batchVertices.empty()) {
                // 创建临时批处理缓冲区
                BufferDesc vbDesc;
                vbDesc.type = BufferType::Vertex;
                vbDesc.size = batchVertices.size() * sizeof(renderer::BlockVertex);
                vbDesc.data = batchVertices.data();
                vbDesc.debugName = "batch_vb";
                auto vbResult = rhi.createBuffer(vbDesc);

                BufferDesc ibDesc;
                ibDesc.type = BufferType::Index;
                ibDesc.size = batchIndices.size() * sizeof(u32);
                ibDesc.data = batchIndices.data();
                ibDesc.debugName = "batch_ib";
                auto ibResult = rhi.createBuffer(ibDesc);

                if (vbResult && ibResult) {
                    rhi.setUniform("uModel", glm::mat4(1.0f));
                    rhi.bindVertexBuffer(*vbResult);
                    rhi.bindIndexBuffer(*ibResult);

                    DrawIndexedCommand cmd;
                    cmd.indexCount = static_cast<u32>(batchIndices.size());
                    cmd.instanceCount = 1;
                    cmd.firstIndex = 0;
                    cmd.vertexOffset = 0;
                    cmd.firstInstance = 0;
                    rhi.drawIndexed(cmd);

                    // 销毁临时缓冲区
                    rhi.destroyBuffer(*vbResult);
                    rhi.destroyBuffer(*ibResult);
                }
            }

            NVE_CORE_DEBUG("Rendered {} chunks this frame (batch rendering)", renderedChunks);

            if (showDebugUI) {
                ImGui::Begin("Nexus Voxel Engine - Phase 2");
                ImGui::Text("Phase 2 Complete!");
                ImGui::Separator();
                ImGui::Text("Components:");
                ImGui::BulletText("ECS Architecture");
                ImGui::BulletText("Camera & Input System");
                ImGui::BulletText("Chunk Mesh Building (Face Culling)");
                ImGui::BulletText("Frustum Culling");
                ImGui::BulletText("World Generation (FastNoise2)");
                ImGui::BulletText("Block Interaction");
                ImGui::Separator();
                ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
                ImGui::Text("Position: (%.1f, %.1f, %.1f)", cameraPos.x, cameraPos.y, cameraPos.z);
                ImGui::Text("Looking at: (%.1f, %.1f, %.1f)", cameraForward.x, cameraForward.y, cameraForward.z);
                ImGui::Text("Rendered Chunks: %d", renderedChunks);
                ImGui::Text("Loaded Chunks: %zu", chunkBuffers.size());
                ImGui::Separator();
                ImGui::Text("Controls:");
                ImGui::BulletText("WASD - Move");
                ImGui::BulletText("Mouse - Look around");
                ImGui::BulletText("Left Click - Break block");
                ImGui::BulletText("Right Click - Place block");
                ImGui::BulletText("Escape - Toggle cursor");
                ImGui::BulletText("F3 - Toggle debug UI");
                ImGui::End();
            }

            rhi.endFrame();
        }

        NVE_CORE_INFO("Engine shutting down...");
        NVE_CORE_INFO("Total chunks loaded: {}", chunkBuffers.size());

        // 清理 LRU 缓存中的缓冲区
        // 注意：LRUCache 没有提供遍历方法，所以我们需要从 chunkIndexCounts 中获取所有键
        for (auto& [key, count] : chunkIndexCounts) {
            auto bufferOpt = chunkBuffers.get(key);
            if (bufferOpt) {
                rhi.destroyBuffer(bufferOpt->first);
                rhi.destroyBuffer(bufferOpt->second);
            }
        }
        chunkBuffers.clear();

        rhi.destroyPipeline(pipeline);
        inputManager.shutdown();
        TaskSystem::getInstance().shutdown();
        ConfigManager::getInstance().shutdown();
        rhi.shutdown();
        LogManager::getInstance().shutdown();

        return 0;
    } catch (const std::exception& e) {
        NVE_CORE_ERROR("Exception caught: {}", e.what());
        
        // 确保资源被释放
        try {
            inputManager.shutdown();
            TaskSystem::getInstance().shutdown();
            ConfigManager::getInstance().shutdown();
            rhi.shutdown();
        } catch (...) {
            // 忽略清理过程中的异常
        }
        
        LogManager::getInstance().shutdown();
        return -1;
    }
}
