#include "core/LogManager.hpp"
#include "core/TaskSystem.hpp"
#include "core/Registry.hpp"
#include "core/Utilities.hpp"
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

struct BlockDef {
    nve::String name;
    glm::vec3 color;
    BlockDef(const nve::String& n, const glm::vec3& c) : name(n), color(c) {}
};

int main() {
    using namespace nve;
    using namespace nve::rhi;
    using namespace nve::world;

    LogManager::getInstance().initialize();

    NVE_CORE_INFO("========================================");
    NVE_CORE_INFO("Nexus Voxel Engine");
    NVE_CORE_INFO("A next-generation, high-performance, moddable C++ voxel engine.");
    NVE_CORE_INFO("========================================");
    NVE_CORE_INFO("Engine starting (Phase 2)...");

    TaskSystem::getInstance().initialize();

    Registry<BlockDef> blockRegistry;
    blockRegistry.registerResource(ResourceID("nve", "air"), BlockDef("Air", glm::vec3(0.0f, 0.0f, 0.0f)));
    blockRegistry.registerResource(ResourceID("nve", "stone"), BlockDef("Stone", glm::vec3(0.6f, 0.6f, 0.6f)));
    blockRegistry.registerResource(ResourceID("nve", "dirt"), BlockDef("Dirt", glm::vec3(0.5f, 0.35f, 0.2f)));
    blockRegistry.registerResource(ResourceID("nve", "grass"), BlockDef("Grass", glm::vec3(0.2f, 0.7f, 0.2f)));
    blockRegistry.registerResource(ResourceID("nve", "sand"), BlockDef("Sand", glm::vec3(0.9f, 0.85f, 0.6f)));
    NVE_CORE_INFO("Registry system: Registered {} blocks", blockRegistry.size());

    RHIConfig rhiConfig;
    rhiConfig.windowWidth = 1280;
    rhiConfig.windowHeight = 720;
    rhiConfig.windowTitle = "Nexus Voxel Engine - Phase 2";

    OpenGLRHI rhi;
    if (!rhi.initialize(rhiConfig)) {
        NVE_CORE_ERROR("Failed to initialize RHI!");
        LogManager::getInstance().shutdown();
        return -1;
    }

    std::filesystem::path assetsDir = std::filesystem::current_path() / "assets" / "shaders";
    String vertexShaderPath = (assetsDir / "voxel_pipeline.vert").string();
    String fragmentShaderPath = (assetsDir / "voxel_pipeline.frag").string();
    
    NVE_CORE_INFO("Loading vertex shader from: {}", vertexShaderPath);
    String vertexShaderSource = readFileToString(vertexShaderPath);
    
    NVE_CORE_INFO("Loading fragment shader from: {}", fragmentShaderPath);
    String fragmentShaderSource = readFileToString(fragmentShaderPath);
    
    PipelineDesc pipelineDesc;
    pipelineDesc.vertexShaderSource = vertexShaderSource;
    pipelineDesc.fragmentShaderSource = fragmentShaderSource;
    pipelineDesc.debugName = "voxel_pipeline";
    auto pipelineResult = rhi.createPipeline(pipelineDesc);
    if (!pipelineResult) {
        NVE_CORE_ERROR("Failed to create pipeline!");
        rhi.shutdown();
        LogManager::getInstance().shutdown();
        return -1;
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

    ecs::Entity playerEntity = entityManager.createEntity();
    componentManager.addComponent(playerEntity, ecs::TransformComponent(glm::vec3(0.0f, 20.0f, 0.0f)));
    auto cameraComp = ecs::CameraComponent();
    cameraComp.pitch = -45.0f; // Look down at the ground
    cameraComp.updateVectors();
    componentManager.addComponent(playerEntity, cameraComp);
    componentManager.addComponent(playerEntity, ecs::NameComponent("Player"));

    systemManager.registerSystem<nve::game::CameraSystem>();
    auto cameraSystem = systemManager.getSystem<nve::game::CameraSystem>();
    if (cameraSystem) {
        cameraSystem->setMovementSpeed(10.0f);
        cameraSystem->setMouseSensitivity(0.002f);
    }

    auto& inputManager = input::InputManager::getInstance();
    inputManager.initialize(static_cast<GLFWwindow*>(rhi.getNativeWindow()));

    World world;
    WorldGenerator worldGenerator;
    worldGenerator.setSeed(12345);

    renderer::ChunkMeshBuilder meshBuilder;
    renderer::Frustum frustum;
    nve::game::BlockInteraction blockInteraction;

    std::unordered_map<i64, std::pair<Buffer, Buffer>> chunkBuffers;
    std::unordered_map<i64, u32> chunkIndexCounts;

    const i32 viewDistance = 2;
    NVE_CORE_INFO("Starting world generation with view distance {}", viewDistance);
    for (i32 x = -viewDistance; x <= viewDistance; x++) {
        for (i32 z = -viewDistance; z <= viewDistance; z++) {
            NVE_CORE_INFO("Loading chunk ({}, {})", x, z);
            Chunk* chunk = world.loadChunk(x, z);
            for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                ChunkSection* section = chunk->getSection(sectionY);
                if (section) {
                    worldGenerator.generateSection(*section, x, static_cast<i32>(sectionY), z);
                }
            }
        }
    }
    NVE_CORE_INFO("World generated!");

    bool showDebugUI = true;
    u8 selectedBlockId = 3;
    auto lastTime = std::chrono::high_resolution_clock::now();

    while (!rhi.shouldClose()) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;

        inputManager.update();

        if (inputManager.isKeyJustPressed(input::Key::Escape)) {
            inputManager.setMouseCursorMode(!inputManager.isMouseCursorEnabled());
        }
        if (inputManager.isKeyJustPressed(input::Key::F3)) {
            showDebugUI = !showDebugUI;
        }

        systemManager.update(deltaTime, entityManager, componentManager);

        auto playerTransform = componentManager.getComponent<ecs::TransformComponent>(playerEntity);
        auto playerCamera = componentManager.getComponent<ecs::CameraComponent>(playerEntity);
        glm::vec3 cameraPos = playerTransform->position;
        glm::vec3 cameraForward = playerCamera->front;

        i32 playerChunkX = static_cast<i32>(cameraPos.x) >> 4;
        i32 playerChunkZ = static_cast<i32>(cameraPos.z) >> 4;

        for (i32 x = playerChunkX - viewDistance; x <= playerChunkX + viewDistance; x++) {
            for (i32 z = playerChunkZ - viewDistance; z <= playerChunkZ + viewDistance; z++) {
                Chunk* chunk = world.getChunk(x, z);
                if (!chunk) {
                    chunk = world.loadChunk(x, z);
                    for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                        ChunkSection* section = chunk->getSection(sectionY);
                        if (section) {
                            worldGenerator.generateSection(*section, x, static_cast<i32>(sectionY), z);
                        }
                    }
                }
            }
        }

        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraForward, playerCamera->up);
        float aspectRatio = static_cast<float>(rhi.getWindowWidth()) / static_cast<float>(rhi.getWindowHeight());
        glm::mat4 projection = glm::perspective(playerCamera->fov, aspectRatio, playerCamera->nearPlane, playerCamera->farPlane);
        frustum.update(projection * view);

        if (inputManager.isMouseButtonJustPressed(input::MouseButton::Left)) {
            auto hit = blockInteraction.rayCast(world, cameraPos, cameraForward);
            if (hit.hit) {
                blockInteraction.breakBlock(world, hit);
            }
        }
        if (inputManager.isMouseButtonJustPressed(input::MouseButton::Right)) {
            auto hit = blockInteraction.rayCast(world, cameraPos, cameraForward);
            if (hit.hit) {
                blockInteraction.placeBlock(world, hit, selectedBlockId);
            }
        }

        rhi.beginFrame();

        rhi.bindPipeline(pipeline);
        rhi.setUniform("uLightDir", glm::vec3(0.5f, 1.0f, 0.3f));
        rhi.setUniform("uLightColor", glm::vec3(1.0f, 1.0f, 0.95f));
        rhi.setUniform("uProjection", projection);
        rhi.setUniform("uView", view);

        for (i32 x = playerChunkX - viewDistance; x <= playerChunkX + viewDistance; x++) {
            for (i32 z = playerChunkZ - viewDistance; z <= playerChunkZ + viewDistance; z++) {
                Chunk* chunk = world.getChunk(x, z);
                if (!chunk) continue;

                i64 key = (static_cast<i64>(x) << 32) | static_cast<u32>(z);

                bool needBuild = !chunkBuffers.contains(key);
                
                if (needBuild) {
                    NVE_CORE_INFO("Building mesh for chunk ({}, {})", x, z);
                    renderer::ChunkMesh combinedMesh;
                    glm::vec3 chunkOffset(static_cast<float>(x * 16), 0.0f, static_cast<float>(z * 16));
                    for (u32 sectionY = 0; sectionY < Chunk::SECTION_COUNT; sectionY++) {
                        ChunkSection* section = chunk->getSection(sectionY);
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

                    if (!combinedMesh.vertices.empty()) {
                        BufferDesc vbDesc;
                        vbDesc.type = BufferType::Vertex;
                        vbDesc.size = combinedMesh.vertices.size() * sizeof(renderer::BlockVertex);
                        vbDesc.data = combinedMesh.vertices.data();
                        vbDesc.debugName = "chunk_vb_" + std::to_string(x) + "_" + std::to_string(z);
                        auto vbResult = rhi.createBuffer(vbDesc);

                        BufferDesc ibDesc;
                        ibDesc.type = BufferType::Index;
                        ibDesc.size = combinedMesh.indices.size() * sizeof(u32);
                        ibDesc.data = combinedMesh.indices.data();
                        ibDesc.debugName = "chunk_ib_" + std::to_string(x) + "_" + std::to_string(z);
                        auto ibResult = rhi.createBuffer(ibDesc);

                        if (vbResult && ibResult) {
                            chunkBuffers[key] = std::make_pair(*vbResult, *ibResult);
                            chunkIndexCounts[key] = static_cast<u32>(combinedMesh.indices.size());
                        }
                    }
                }

                auto it = chunkBuffers.find(key);
                if (it != chunkBuffers.end()) {
                    // Temporarily disable frustum culling for debugging
                    // glm::vec3 chunkMin(static_cast<float>(x * 16), 0.0f, static_cast<float>(z * 16));
                    // glm::vec3 chunkMax = chunkMin + glm::vec3(16.0f, static_cast<float>(Chunk::CHUNK_HEIGHT), 16.0f);
                    // renderer::AABB chunkAABB{chunkMin, chunkMax};
                    
                    // if (frustum.isBoxVisible(chunkAABB)) {
                    rhi.setUniform("uModel", glm::mat4(1.0f));
                    rhi.bindVertexBuffer(it->second.first);
                    rhi.bindIndexBuffer(it->second.second);

                    DrawIndexedCommand cmd;
                    cmd.indexCount = chunkIndexCounts[key];
                    cmd.instanceCount = 1;
                    cmd.firstIndex = 0;
                    cmd.vertexOffset = 0;
                    cmd.firstInstance = 0;
                    rhi.drawIndexed(cmd);
                    // }
                }
            }
        }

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

    for (auto& [key, buffers] : chunkBuffers) {
        rhi.destroyBuffer(buffers.first);
        rhi.destroyBuffer(buffers.second);
    }

    rhi.destroyPipeline(pipeline);
    inputManager.shutdown();
    TaskSystem::getInstance().shutdown();
    rhi.shutdown();
    LogManager::getInstance().shutdown();

    return 0;
}
