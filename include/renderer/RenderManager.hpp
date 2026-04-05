#pragma once

#include "rhi/IRHI.hpp"
#include "renderer/ChunkMeshBuilder.hpp"
#include "renderer/FrustumCulling.hpp"
#include "core/LogManager.hpp"
#include <string>
#include <vector>

namespace nve {
namespace renderer {

class RenderManager {
private:
    nve::rhi::IRHI* rhi_;
    nve::rhi::Pipeline pipeline_;
    nve::rhi::Buffer vertexBuffer_;
    nve::rhi::Buffer indexBuffer_;
    std::string vertexShaderPath_;
    std::string fragmentShaderPath_;
    bool initialized_;
    Frustum frustum_;

public:
    RenderManager();
    ~RenderManager();

    void initialize(nve::rhi::IRHI* rhi, const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
    void shutdown();

    void beginFrame();
    void endFrame();

    void setUniform(const std::string& name, const glm::mat4& value);
    void setUniform(const std::string& name, const glm::vec3& value);

    void renderChunks(const std::vector<BlockVertex>& vertices, const std::vector<u32>& indices);
    void updateFrustum(const glm::mat4& viewProjection);
    
    const Frustum& getFrustum() const { return frustum_; }
    nve::rhi::Pipeline getPipeline() const { return pipeline_; }
};

} // namespace renderer
} // namespace nve