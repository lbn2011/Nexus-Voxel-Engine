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

    // 初始化持久缓冲区
    rhi::BufferDesc vbDesc;
    vbDesc.type = rhi::BufferType::Vertex;
    vbDesc.size = 1024 * 1024 * sizeof(BlockVertex); // 1MB 初始大小
    vbDesc.data = nullptr;
    vbDesc.debugName = "persistent_vb";
    auto vbResult = rhi_->createBuffer(vbDesc);
    if (vbResult) {
        vertexBuffer_ = *vbResult;
    }

    rhi::BufferDesc ibDesc;
    ibDesc.type = rhi::BufferType::Index;
    ibDesc.size = 1024 * 1024 * sizeof(u32); // 1MB 初始大小
    ibDesc.data = nullptr;
    ibDesc.debugName = "persistent_ib";
    auto ibResult = rhi_->createBuffer(ibDesc);
    if (ibResult) {
        indexBuffer_ = *ibResult;
    }

    initialized_ = true;
    NVE_CORE_INFO("RenderManager initialized successfully");
}

void RenderManager::shutdown() {
    if (!initialized_) {
        return;
    }

    rhi_->destroyPipeline(pipeline_);
    
    // 销毁持久缓冲区
    if (vertexBuffer_.handle != 0) {
        rhi_->destroyBuffer(vertexBuffer_);
    }
    if (indexBuffer_.handle != 0) {
        rhi_->destroyBuffer(indexBuffer_);
    }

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

    usize vertexSize = vertices.size() * sizeof(BlockVertex);
    usize indexSize = indices.size() * sizeof(u32);

    // 检查顶点缓冲区大小是否足够
    if (vertexBuffer_.handle == 0 || vertexBuffer_.size < vertexSize) {
        // 销毁旧缓冲区
        if (vertexBuffer_.handle != 0) {
            rhi_->destroyBuffer(vertexBuffer_);
        }
        
        // 创建更大的缓冲区
        rhi::BufferDesc vbDesc;
        vbDesc.type = rhi::BufferType::Vertex;
        vbDesc.size = vertexSize * 2; // 预留两倍空间
        vbDesc.data = vertices.data();
        vbDesc.debugName = "persistent_vb";
        auto vbResult = rhi_->createBuffer(vbDesc);
        if (vbResult) {
            vertexBuffer_ = *vbResult;
        } else {
            NVE_CORE_ERROR("Failed to create vertex buffer");
            return;
        }
    } else {
        // 更新现有缓冲区
        rhi_->updateBuffer(vertexBuffer_, vertices.data(), vertexSize, 0);
    }

    // 检查索引缓冲区大小是否足够
    if (indexBuffer_.handle == 0 || indexBuffer_.size < indexSize) {
        // 销毁旧缓冲区
        if (indexBuffer_.handle != 0) {
            rhi_->destroyBuffer(indexBuffer_);
        }
        
        // 创建更大的缓冲区
        rhi::BufferDesc ibDesc;
        ibDesc.type = rhi::BufferType::Index;
        ibDesc.size = indexSize * 2; // 预留两倍空间
        ibDesc.data = indices.data();
        ibDesc.debugName = "persistent_ib";
        auto ibResult = rhi_->createBuffer(ibDesc);
        if (ibResult) {
            indexBuffer_ = *ibResult;
        } else {
            NVE_CORE_ERROR("Failed to create index buffer");
            return;
        }
    } else {
        // 更新现有缓冲区
        rhi_->updateBuffer(indexBuffer_, indices.data(), indexSize, 0);
    }

    // 绑定缓冲区并绘制
    rhi_->bindVertexBuffer(vertexBuffer_);
    rhi_->bindIndexBuffer(indexBuffer_);

    rhi::DrawIndexedCommand cmd;
    cmd.indexCount = static_cast<u32>(indices.size());
    cmd.instanceCount = 1;
    cmd.firstIndex = 0;
    cmd.vertexOffset = 0;
    cmd.firstInstance = 0;
    rhi_->drawIndexed(cmd);
}

void RenderManager::updateFrustum(const glm::mat4& viewProjection) {
    frustum_.update(viewProjection);
}

} // namespace renderer
} // namespace nve
