#include "renderer/RenderManager.hpp"
#include "core/Utilities.hpp"
#include "core/LogManager.hpp"

namespace nve {
namespace renderer {

RenderManager::RenderManager()
    : rhi_(nullptr),
      initialized_(false) {
}

RenderManager::~RenderManager() {
    if (initialized_) {
        shutdown();
    }
}

void RenderManager::initialize(nve::rhi::IRHI* rhi, const std::string& vertexShaderPath, const std::string& fragmentShaderPath) {
    if (initialized_) {
        NVE_CORE_WARN("RenderManager already initialized");
        return;
    }

    rhi_ = rhi;
    vertexShaderPath_ = vertexShaderPath;
    fragmentShaderPath_ = fragmentShaderPath;

    // 加载着色器
    NVE_CORE_INFO("Loading vertex shader from: {}", vertexShaderPath);
    std::string vertexShaderSource;
    try {
        vertexShaderSource = readFileToString(vertexShaderPath);
    } catch (const std::exception& e) {
        NVE_CORE_ERROR("Failed to load vertex shader: {}", e.what());
        throw std::runtime_error("Failed to load vertex shader!");
    }

    NVE_CORE_INFO("Loading fragment shader from: {}", fragmentShaderPath);
    std::string fragmentShaderSource;
    try {
        fragmentShaderSource = readFileToString(fragmentShaderPath);
    } catch (const std::exception& e) {
        NVE_CORE_ERROR("Failed to load fragment shader: {}", e.what());
        throw std::runtime_error("Failed to load fragment shader!");
    }

    // 创建管道
    rhi::PipelineDesc pipelineDesc;
    pipelineDesc.vertexShaderSource = vertexShaderSource;
    pipelineDesc.fragmentShaderSource = fragmentShaderSource;
    pipelineDesc.debugName = "voxel_pipeline";
    auto pipelineResult = rhi_->createPipeline(pipelineDesc);
    if (!pipelineResult) {
        NVE_CORE_ERROR("Failed to create pipeline");
        return;
    }
    pipeline_ = *pipelineResult;

    initialized_ = true;
    NVE_CORE_INFO("RenderManager initialized successfully");
}

void RenderManager::shutdown() {
    if (!initialized_) {
        return;
    }

    rhi_->destroyPipeline(pipeline_);

    rhi_ = nullptr;
    initialized_ = false;
    NVE_CORE_INFO("RenderManager shutdown successfully");
}

void RenderManager::beginFrame() {
    if (!initialized_) {
        NVE_CORE_ERROR("RenderManager not initialized");
        return;
    }

    rhi_->beginFrame();
    rhi_->bindPipeline(pipeline_);
}

void RenderManager::endFrame() {
    if (!initialized_) {
        NVE_CORE_ERROR("RenderManager not initialized");
        return;
    }

    rhi_->endFrame();
}

void RenderManager::setUniform(const std::string& name, const glm::mat4& value) {
    if (!initialized_) {
        NVE_CORE_ERROR("RenderManager not initialized");
        return;
    }

    rhi_->setUniform(name, value);
}

void RenderManager::setUniform(const std::string& name, const glm::vec3& value) {
    if (!initialized_) {
        NVE_CORE_ERROR("RenderManager not initialized");
        return;
    }

    rhi_->setUniform(name, value);
}

void RenderManager::renderChunks(const std::vector<BlockVertex>& vertices, const std::vector<u32>& indices) {
    if (!initialized_) {
        NVE_CORE_ERROR("RenderManager not initialized");
        return;
    }

    if (vertices.empty() || indices.empty()) {
        return;
    }

    // 创建临时批处理缓冲区
    rhi::BufferDesc vbDesc;
    vbDesc.type = rhi::BufferType::Vertex;
    vbDesc.size = vertices.size() * sizeof(BlockVertex);
    vbDesc.data = vertices.data();
    vbDesc.debugName = "batch_vb";
    auto vbResult = rhi_->createBuffer(vbDesc);

    rhi::BufferDesc ibDesc;
    ibDesc.type = rhi::BufferType::Index;
    ibDesc.size = indices.size() * sizeof(u32);
    ibDesc.data = indices.data();
    ibDesc.debugName = "batch_ib";
    auto ibResult = rhi_->createBuffer(ibDesc);

    if (vbResult && ibResult) {
        rhi_->bindVertexBuffer(*vbResult);
        rhi_->bindIndexBuffer(*ibResult);

        rhi::DrawIndexedCommand cmd;
        cmd.indexCount = static_cast<u32>(indices.size());
        cmd.instanceCount = 1;
        cmd.firstIndex = 0;
        cmd.vertexOffset = 0;
        cmd.firstInstance = 0;
        rhi_->drawIndexed(cmd);

        // 销毁临时缓冲区
        rhi_->destroyBuffer(*vbResult);
        rhi_->destroyBuffer(*ibResult);
    }
}

void RenderManager::updateFrustum(const glm::mat4& viewProjection) {
    frustum_.update(viewProjection);
}

} // namespace renderer
} // namespace nve
