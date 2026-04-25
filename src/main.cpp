#include "core/LogManager.hpp"
#include "core/TaskSystem.hpp"
#include "core/Registry.hpp"
#include "core/Utilities.hpp"
#include "core/ConfigManager.hpp"
#include "core/MemoryOptimizer.hpp"
#include "rhi/OpenGLRHI.hpp"
#include "world/World.hpp"
#include "world/WorldGenerator.hpp"
#include "world/ChunkManager.hpp"
#include "ecs/Entity.hpp"
#include "ecs/Component.hpp"
#include "ecs/System.hpp"
#include "ecs/Components.hpp"
#include "input/InputManager.hpp"
#include "game/CameraSystem.hpp"
#include "renderer/ChunkMeshBuilder.hpp"
#include "renderer/FrustumCulling.hpp"
#include "renderer/RenderManager.hpp"
#include "game/BlockInteraction.hpp"
#include "physics/PhysicsEngine.hpp"
#include "physics/BlockShapeRegistry.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <string>
#include <vector>
#include <chrono>
#include <filesystem>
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

int main(int argc, char* argv[]) {
    (void)argc;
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



    LogManager::getInstance().initialize(argv[0]);

    // 在日志系统初始化之后显式初始化内存优化器，避免静态构造期间的日志调用
    g_memoryOptimizer.init();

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
    renderer::RenderManager renderManager;
    try {
        if (!rhi.initialize(rhiConfig)) {
            throw std::runtime_error("Failed to initialize RHI!");
        }

        // 获取可执行文件所在目录
        std::filesystem::path exePath = std::filesystem::canonical(std::filesystem::path(argv[0])).parent_path();
        std::filesystem::path assetsDir = exePath / "assets" / "shaders";
        String vertexShaderPath = (assetsDir / "voxel_pipeline.vert").string();
        String fragmentShaderPath = (assetsDir / "voxel_pipeline.frag").string();

        // 初始化渲染管理器
        renderManager.initialize(&rhi, vertexShaderPath, fragmentShaderPath);

        ecs::EntityManager entityManager;
        ecs::ComponentManager componentManager;
        ecs::SystemManager systemManager;

        componentManager.registerComponent<ecs::TransformComponent>();
        componentManager.registerComponent<ecs::CameraComponent>();
        componentManager.registerComponent<ecs::PhysicsComponent>();
        componentManager.registerComponent<ecs::AABBComponent>();
        componentManager.registerComponent<ecs::NameComponent>();

        // 初始化方块形状注册表
        auto& blockShapeRegistry = nve::physics::BlockShapeRegistry::getInstance();
        (void)blockShapeRegistry;
        NVE_CORE_INFO("BlockShapeRegistry initialized with standard shapes");

        World world;
        WorldGenerator worldGenerator;
        // 世界生成配置
        i32 worldSeed = config.getInt("world.seed", 12345);
        worldGenerator.setSeed(worldSeed);

        renderer::ChunkMeshBuilder meshBuilder;
        nve::game::BlockInteraction blockInteraction;

        // 初始化物理引擎
        float gravity = config.getFloat("physics.gravity", 9.81f);
        float airResistance = config.getFloat("physics.air_resistance", 0.01f);
        nve::physics::PhysicsEngine physicsEngine(gravity, airResistance);
        physicsEngine.setWorld(&world);
        NVE_CORE_INFO("PhysicsEngine initialized with gravity = {}", gravity);

        // 玩家配置
        float playerSpawnX = config.getFloat("player.spawn.x", 0.0f);
        float playerSpawnZ = config.getFloat("player.spawn.z", 0.0f);
        float fallbackY = config.getFloat("player.spawn.fallback_y", 100.0f);
        glm::vec3 playerSize = glm::vec3(
            config.getFloat("player.size.x", 0.8f),
            config.getFloat("player.size.y", 1.8f),
            config.getFloat("player.size.z", 0.8f)
        );
        float cameraInitialPitch = config.getFloat("camera.initial_pitch", -15.0f); // 稍微向下看
        float cameraMovementSpeed = config.getFloat("camera.movement_speed", 10.0f);
        float cameraMouseSensitivity = config.getFloat("camera.mouse_sensitivity", 0.002f);
        String playerName = config.getString("player.name", "Player");

        // 在地面上创建玩家物理实体
        std::optional<size_t> playerPhysicsId = physicsEngine.createEntityOnGround(
            playerSpawnX,
            playerSpawnZ,
            playerSize,
            1.0f,
            false,
            fallbackY
        );

        // 获取玩家的实际生成位置
        glm::vec3 playerSpawnPosition;
        if (playerPhysicsId.has_value()) {
            auto* playerPhysicsEntity = physicsEngine.getEntity(playerPhysicsId.value());
            if (playerPhysicsEntity) {
                playerSpawnPosition = playerPhysicsEntity->position;
                NVE_CORE_INFO("Player spawned at position: ({:.1f}, {:.1f}, {:.1f})", 
                    playerSpawnPosition.x, playerSpawnPosition.y, playerSpawnPosition.z);
            } else {
                // 备用位置
                playerSpawnPosition = glm::vec3(playerSpawnX, fallbackY + playerSize.y * 0.5f, playerSpawnZ);
                NVE_CORE_WARN("Failed to get player physics entity, using fallback position");
            }
        } else {
            // 备用位置
            playerSpawnPosition = glm::vec3(playerSpawnX, fallbackY + playerSize.y * 0.5f, playerSpawnZ);
            NVE_CORE_WARN("Failed to create player on ground, using fallback position");
        }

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
        // 默认禁用鼠标光标，以便可以通过鼠标调整视角
        inputManager.setMouseCursorMode(false);
        NVE_CORE_INFO("Cursor disabled by default for mouse look");

        // 创建 ChunkManager
        ChunkManager chunkManager(world, worldGenerator, meshBuilder);
        chunkManager.initialize();

        // 游戏配置
        bool showDebugUI = config.getBool("game.debug_ui", true);
        u8 selectedBlockId = static_cast<u8>(config.getInt("game.selected_block_id", 3)); // Grass block
        auto lastTime = std::chrono::high_resolution_clock::now();
        int frameCount = 0;
        int tickCount = 0;
        auto lastFpsUpdate = std::chrono::high_resolution_clock::now();
        auto lastTickUpdate = std::chrono::high_resolution_clock::now();
        float fps = 0.0f;
        float tps = 0.0f;

        while (!rhi.shouldClose()) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
            lastTime = currentTime;

            // 限制最大 deltaTime，防止物理爆炸
            deltaTime = std::min(deltaTime, 0.1f);

            frameCount++;
            tickCount++;
            
            // 更新FPS
            if (std::chrono::duration<float>(currentTime - lastFpsUpdate).count() >= 1.0f) {
                fps = frameCount / std::chrono::duration<float>(currentTime - lastFpsUpdate).count();
                NVE_CORE_INFO("FPS: {:.1f}, TPS: {:.1f}, Delta Time: {:.3f}ms", fps, tps, deltaTime * 1000.0f);
                frameCount = 0;
                lastFpsUpdate = currentTime;
            }
            
            // 更新TPS
            if (std::chrono::duration<float>(currentTime - lastTickUpdate).count() >= 1.0f) {
                tps = tickCount / std::chrono::duration<float>(currentTime - lastTickUpdate).count();
                tickCount = 0;
                lastTickUpdate = currentTime;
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

            // 获取玩家物理实体并处理输入移动
            glm::vec3 movementInput(0.0f);
            glm::vec3 cameraPos;
            glm::vec3 cameraForward;
            glm::vec3 cameraRight;
            glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);
            float cameraFov = glm::radians(70.0f);
            float cameraNear = 0.1f;
            float cameraFar = 1000.0f;
            
            if (playerPhysicsId.has_value()) {
                auto* playerPhysicsEntity = physicsEngine.getEntity(playerPhysicsId.value());
                if (playerPhysicsEntity) {
                    auto playerTransform = componentManager.getComponent<ecs::TransformComponent>(playerEntity);
                    auto playerCamera = componentManager.getComponent<ecs::CameraComponent>(playerEntity);
                    
                    cameraForward = playerCamera->front;
                    cameraRight = playerCamera->right;
                    cameraUp = playerCamera->up;
                    cameraFov = playerCamera->fov;
                    cameraNear = playerCamera->nearPlane;
                    cameraFar = playerCamera->farPlane;
                    
                    // 只在水平面上移动
                    glm::vec3 forwardHorizontal = glm::normalize(glm::vec3(cameraForward.x, 0.0f, cameraForward.z));
                    glm::vec3 rightHorizontal = glm::normalize(glm::vec3(cameraRight.x, 0.0f, cameraRight.z));
                    
                    // 处理 WASD 输入
                    if (inputManager.isKeyPressed(input::Key::W)) {
                        movementInput += forwardHorizontal;
                    }
                    if (inputManager.isKeyPressed(input::Key::S)) {
                        movementInput -= forwardHorizontal;
                    }
                    if (inputManager.isKeyPressed(input::Key::A)) {
                        movementInput -= rightHorizontal;
                    }
                    if (inputManager.isKeyPressed(input::Key::D)) {
                        movementInput += rightHorizontal;
                    }
                    
                    // 跳跃（只有在地面上才可以跳）
                    if (inputManager.isKeyJustPressed(input::Key::Space) && playerPhysicsEntity->isOnGround) {
                        playerPhysicsEntity->velocity.y = 8.0f; // 跳跃速度
                        playerPhysicsEntity->isOnGround = false;
                        NVE_CORE_DEBUG("Player jumped!");
                    }
                    
                    // 应用移动速度
                    float moveSpeed = playerPhysicsEntity->isOnGround ? 8.0f : 5.0f; // 在地面上更快
                    if (glm::length(movementInput) > 0.0001f) {
                        movementInput = glm::normalize(movementInput) * moveSpeed;
                        playerPhysicsEntity->velocity.x = movementInput.x;
                        playerPhysicsEntity->velocity.z = movementInput.z;
                    } else {
                        // 如果没有输入，保留一些惯性（由 PhysicsEngine 的 airResistance 处理）
                    }
                    
                    // 更新物理
                    physicsEngine.update(deltaTime);
                    
                    // 将物理实体的位置同步到 ECS 相机
                    playerTransform->position = playerPhysicsEntity->position;
                    cameraPos = playerTransform->position;
                }
            } else {
                // 备用方案：使用旧的相机系统
                systemManager.update(deltaTime, entityManager, componentManager);
                auto playerTransform = componentManager.getComponent<ecs::TransformComponent>(playerEntity);
                auto playerCamera = componentManager.getComponent<ecs::CameraComponent>(playerEntity);
                cameraPos = playerTransform->position;
                cameraForward = playerCamera->front;
                cameraUp = playerCamera->up;
                cameraFov = playerCamera->fov;
                cameraNear = playerCamera->nearPlane;
                cameraFar = playerCamera->farPlane;
            }

            // 每50帧记录一次玩家位置
            if (frameCount % 50 == 0) {
                NVE_CORE_INFO("Player position: ({:.1f}, {:.1f}, {:.1f}), looking at: ({:.1f}, {:.1f}, {:.1f})", 
                    cameraPos.x, cameraPos.y, cameraPos.z, 
                    cameraForward.x, cameraForward.y, cameraForward.z);
            }

            // 更新区块管理器
            chunkManager.update(cameraPos);

            glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraForward, cameraUp);
            float aspectRatio = static_cast<float>(rhi.getWindowWidth()) / static_cast<float>(rhi.getWindowHeight());
            glm::mat4 projection = glm::perspective(cameraFov, aspectRatio, cameraNear, cameraFar);
            renderManager.updateFrustum(projection * view);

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

            // 开始渲染帧
            renderManager.beginFrame();

            // 设置渲染 uniforms
            renderManager.setUniform("uLightDir", glm::vec3(0.5f, 1.0f, 0.3f));
            renderManager.setUniform("uLightColor", glm::vec3(1.0f, 1.0f, 0.95f));
            renderManager.setUniform("uProjection", projection);
            renderManager.setUniform("uView", view);
            renderManager.setUniform("uModel", glm::mat4(1.0f)); // 单位矩阵

            // 批处理渲染
            std::vector<renderer::BlockVertex> batchVertices;
            std::vector<u32> batchIndices;
            int renderedChunks = 0;
            
            // 收集渲染数据
            chunkManager.collectRenderData(batchVertices, batchIndices, renderedChunks);

            // 执行批处理渲染
            renderManager.renderChunks(batchVertices, batchIndices);

            NVE_CORE_DEBUG("Rendered {} chunks this frame (batch rendering)", renderedChunks);

            if (showDebugUI) {
                ImGui::Begin("Nexus Voxel Engine - Physics Update");
                ImGui::Text("Physics System Integrated!");
                ImGui::Separator();
                ImGui::Text("Components:");
                ImGui::BulletText("ECS Architecture");
                ImGui::BulletText("Camera & Input System");
                ImGui::BulletText("Chunk Mesh Building (Face Culling)");
                ImGui::BulletText("Frustum Culling");
                ImGui::BulletText("World Generation (FastNoise2)");
                ImGui::BulletText("Block Interaction");
                ImGui::BulletText("Physics & Collision System (New!)");
                ImGui::BulletText("Automatic Ground Spawning (New!)");
                ImGui::Separator();
                ImGui::Text("Performance:");
                ImGui::Text("FPS: %.1f", fps);
                ImGui::Text("TPS: %.1f", tps);
                ImGui::Text("Delta Time: %.3fms", deltaTime * 1000.0f);
                ImGui::Separator();
                ImGui::Text("Player:");
                ImGui::Text("Position: (%.1f, %.1f, %.1f)", cameraPos.x, cameraPos.y, cameraPos.z);
                ImGui::Text("Looking at: (%.1f, %.1f, %.1f)", cameraForward.x, cameraForward.y, cameraForward.z);
                
                // 显示物理状态
                if (playerPhysicsId.has_value()) {
                    auto* playerPhysicsEntity = physicsEngine.getEntity(playerPhysicsId.value());
                    if (playerPhysicsEntity) {
                        ImGui::Separator();
                        ImGui::Text("Physics:");
                        ImGui::Text("Velocity: (%.2f, %.2f, %.2f)", 
                            playerPhysicsEntity->velocity.x, 
                            playerPhysicsEntity->velocity.y, 
                            playerPhysicsEntity->velocity.z);
                        ImGui::Text("On Ground: %s", playerPhysicsEntity->isOnGround ? "Yes" : "No");
                        ImGui::Text("Entity Count: %zu", physicsEngine.getEntityCount());
                    }
                }
                
                ImGui::Separator();
                ImGui::Text("World:");
                ImGui::Text("Rendered Chunks: %d", renderedChunks);
                ImGui::Text("Loaded Chunks: %zu", chunkManager.getLoadedChunksCount());
                ImGui::Text("View Distance: 2");
                ImGui::Separator();
                ImGui::Text("Controls:");
                ImGui::BulletText("WASD - Move");
                ImGui::BulletText("Space - Jump (on ground only)");
                ImGui::BulletText("Mouse - Look around");
                ImGui::BulletText("Left Click - Break block");
                ImGui::BulletText("Right Click - Place block");
                ImGui::BulletText("Escape - Toggle cursor");
                ImGui::BulletText("F3 - Toggle debug UI");
                ImGui::End();
            }

            renderManager.endFrame();
        }

        NVE_CORE_INFO("Engine shutting down...");
        NVE_CORE_INFO("Total chunks loaded: {}", chunkManager.getLoadedChunksCount());

        // 清理区块管理器
        chunkManager.cleanup(rhi);

        // 关闭渲染管理器
        renderManager.shutdown();
        inputManager.shutdown();
        TaskSystem::getInstance().shutdown();
        ConfigManager::getInstance().shutdown();
        rhi.shutdown();
        // 在关闭日志系统之前，优雅关闭内存优化器
        g_memoryOptimizer.shutdown();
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
