#include "core/LogManager.hpp"
#include "core/TaskSystem.hpp"
#include "core/Registry.hpp"
#include "rhi/OpenGLRHI.hpp"
#include "world/World.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <string>

constexpr const char* VERTEX_SHADER_SOURCE = R"(
#version 450 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;

out vec3 vertexColor;

uniform mat4 uProjection;
uniform mat4 uView;
uniform mat4 uModel;

void main() {
    gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);
    vertexColor = aColor;
}
)";

constexpr const char* FRAGMENT_SHADER_SOURCE = R"(
#version 450 core
in vec3 vertexColor;
out vec4 FragColor;

void main() {
    FragColor = vec4(vertexColor, 1.0);
}
)";

float cubeVertices[] = {
    -0.5f, -0.5f, 0.5f,  1.0f, 0.0f, 0.0f,
     0.5f, -0.5f, 0.5f,  0.0f, 1.0f, 0.0f,
     0.5f,  0.5f, 0.5f,  0.0f, 0.0f, 1.0f,
    -0.5f,  0.5f, 0.5f,  1.0f, 1.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.5f, 0.5f, 0.5f,
    -0.5f,  0.5f, -0.5f,  1.0f, 0.5f, 0.0f
};

unsigned int cubeIndices[] = {
    0, 1, 2, 2, 3, 0,
    1, 5, 6, 6, 2, 1,
    5, 4, 7, 7, 6, 5,
    4, 0, 3, 3, 7, 4,
    3, 2, 6, 6, 7, 3,
    4, 5, 1, 1, 0, 4
};

struct BlockDefinition {
    nve::String name;
    glm::vec3 color;

    BlockDefinition(const nve::String& n, const glm::vec3& c) : name(n), color(c) {}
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

    NVE_CORE_INFO("Engine starting...");

    TaskSystem::getInstance().initialize();

    auto testFuture = TaskSystem::getInstance().submit([]() {
        NVE_CORE_INFO("Task system test: Task running on thread pool!");
        for (int i = 0; i < 5; i++) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        NVE_CORE_INFO("Task system test: Task completed!");
        return 42;
    });

    Registry<BlockDefinition> blockRegistry;
    blockRegistry.registerResource(ResourceID("nve", "stone"), BlockDefinition("Stone", glm::vec3(0.6f, 0.6f, 0.6f)));
    blockRegistry.registerResource(ResourceID("nve", "dirt"), BlockDefinition("Dirt", glm::vec3(0.5f, 0.35f, 0.2f)));
    blockRegistry.registerResource(ResourceID("nve", "grass"), BlockDefinition("Grass", glm::vec3(0.2f, 0.7f, 0.2f)));
    NVE_CORE_INFO("Registry system: Registered {} blocks", blockRegistry.size());

    RHIConfig rhiConfig;
    rhiConfig.windowWidth = 1280;
    rhiConfig.windowHeight = 720;
    rhiConfig.windowTitle = "Nexus Voxel Engine - Phase 1";

    OpenGLRHI rhi;
    if (!rhi.initialize(rhiConfig)) {
        NVE_CORE_ERROR("Failed to initialize RHI!");
        LogManager::getInstance().shutdown();
        return -1;
    }

    PipelineDesc pipelineDesc;
    pipelineDesc.vertexShaderSource = VERTEX_SHADER_SOURCE;
    pipelineDesc.fragmentShaderSource = FRAGMENT_SHADER_SOURCE;
    pipelineDesc.debugName = "cube_pipeline";
    auto pipelineResult = rhi.createPipeline(pipelineDesc);
    if (!pipelineResult) {
        NVE_CORE_ERROR("Failed to create pipeline!");
        rhi.shutdown();
        LogManager::getInstance().shutdown();
        return -1;
    }
    auto pipeline = *pipelineResult;

    BufferDesc vertexBufferDesc;
    vertexBufferDesc.type = BufferType::Vertex;
    vertexBufferDesc.size = sizeof(cubeVertices);
    vertexBufferDesc.data = cubeVertices;
    vertexBufferDesc.debugName = "cube_vertices";
    auto vertexBufferResult = rhi.createBuffer(vertexBufferDesc);
    if (!vertexBufferResult) {
        NVE_CORE_ERROR("Failed to create vertex buffer!");
        rhi.shutdown();
        LogManager::getInstance().shutdown();
        return -1;
    }
    auto vertexBuffer = *vertexBufferResult;

    BufferDesc indexBufferDesc;
    indexBufferDesc.type = BufferType::Index;
    indexBufferDesc.size = sizeof(cubeIndices);
    indexBufferDesc.data = cubeIndices;
    indexBufferDesc.debugName = "cube_indices";
    auto indexBufferResult = rhi.createBuffer(indexBufferDesc);
    if (!indexBufferResult) {
        NVE_CORE_ERROR("Failed to create index buffer!");
        rhi.shutdown();
        LogManager::getInstance().shutdown();
        return -1;
    }
    auto indexBuffer = *indexBufferResult;

    World world;
    for (i32 x = -2; x <= 2; x++) {
        for (i32 z = -2; z <= 2; z++) {
            Chunk* chunk = world.loadChunk(x, z);
            for (i32 bx = 0; bx < 16; bx++) {
                for (i32 bz = 0; bz < 16; bz++) {
                    for (i32 by = 0; by < 10; by++) {
                        chunk->setBlockId(bx, by, bz, 1);
                    }
                }
            }
        }
    }
    NVE_CORE_INFO("World created with blocks!");

    auto testResult = testFuture.get();
    NVE_CORE_INFO("Task system test: Result = {}", testResult);

    float cameraAngle = 0.0f;
    glm::vec3 cameraPos(5.0f, 5.0f, 5.0f);
    glm::vec3 cameraTarget(0.0f, 0.0f, 0.0f);
    glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);

    while (!rhi.shouldClose()) {
        rhi.beginFrame();

        cameraAngle += 0.005f;
        cameraPos.x = 8.0f * sin(cameraAngle);
        cameraPos.z = 8.0f * cos(cameraAngle);
        cameraPos.y = 6.0f;

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            static_cast<float>(rhi.getWindowWidth()) / static_cast<float>(rhi.getWindowHeight()),
            0.1f, 100.0f
        );

        glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, cameraUp);

        rhi.bindPipeline(pipeline);
        rhi.bindVertexBuffer(vertexBuffer);
        rhi.bindIndexBuffer(indexBuffer);

        for (i32 x = -2; x <= 2; x++) {
            for (i32 z = -2; z <= 2; z++) {
                glm::mat4 model = glm::translate(glm::mat4(1.0f), 
                    glm::vec3(static_cast<float>(x * 16), 0.0f, static_cast<float>(z * 16)));
                
                rhi.setUniform("uProjection", projection);
                rhi.setUniform("uView", view);
                rhi.setUniform("uModel", model);

                DrawIndexedCommand cmd;
                cmd.indexCount = 36;
                cmd.instanceCount = 1;
                cmd.firstIndex = 0;
                cmd.vertexOffset = 0;
                cmd.firstInstance = 0;
                rhi.drawIndexed(cmd);
            }
        }

        ImGui::Begin("Nexus Voxel Engine - Phase 1");
        ImGui::Text("Phase 1 Complete!");
        ImGui::Text("Components:");
        ImGui::BulletText("CMake Build System");
        ImGui::BulletText("Log System (spdlog)");
        ImGui::BulletText("Task System (Thread Pool)");
        ImGui::BulletText("RHI Abstraction (OpenGL)");
        ImGui::BulletText("World Data Structures (SOA)");
        ImGui::BulletText("Registry System");
        ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
        ImGui::End();

        rhi.endFrame();
    }

    NVE_CORE_INFO("Engine shutting down...");

    TaskSystem::getInstance().shutdown();
    rhi.shutdown();
    LogManager::getInstance().shutdown();

    return 0;
}
