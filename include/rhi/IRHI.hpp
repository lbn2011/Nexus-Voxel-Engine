#pragma once

#include "core/Types.hpp"
#include <glm/glm.hpp>
#include <memory>
#include <expected>

namespace nve::rhi {

enum class RHIError {
    None = 0,
    InitializationFailed,
    ResourceCreationFailed,
    ShaderCompilationFailed,
    InvalidState,
    OutOfMemory
};

enum class BufferType {
    Vertex,
    Index,
    Uniform,
    Storage,
    Indirect
};

struct BufferDesc {
    BufferType type;
    usize size;
    const void* data = nullptr;
    String debugName;
};

struct Buffer {
    u64 handle = 0;
    BufferType type = BufferType::Vertex;
    usize size = 0;
};

enum class ShaderType {
    Vertex,
    Fragment,
    Compute
};

struct ShaderDesc {
    ShaderType type;
    String source;
    String debugName;
};

struct Shader {
    u64 handle = 0;
    ShaderType type = ShaderType::Vertex;
};

struct PipelineDesc {
    String vertexShaderSource;
    String fragmentShaderSource;
    bool useDepthTest = true;
    String debugName;
};

struct Pipeline {
    u64 handle = 0;
};

struct DrawIndexedCommand {
    u32 indexCount;
    u32 instanceCount;
    u32 firstIndex;
    i32 vertexOffset;
    u32 firstInstance;
};

struct RHIConfig {
    u32 windowWidth = 1280;
    u32 windowHeight = 720;
    String windowTitle = "Nexus Voxel Engine";
    bool enableVSync = true;
};

class IRHI {
public:
    virtual ~IRHI() = default;

    virtual bool initialize(const RHIConfig& config) = 0;
    virtual void shutdown() = 0;

    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;

    virtual bool shouldClose() = 0;
    virtual void pollEvents() = 0;
    virtual void setClearColor(const glm::vec4& color) = 0;

    virtual Result<Buffer, RHIError> createBuffer(const BufferDesc& desc) = 0;
    virtual void destroyBuffer(Buffer& buffer) = 0;
    virtual void updateBuffer(Buffer& buffer, const void* data, usize size, usize offset = 0) = 0;

    virtual Result<Shader, RHIError> createShader(const ShaderDesc& desc) = 0;
    virtual void destroyShader(Shader& shader) = 0;

    virtual Result<Pipeline, RHIError> createPipeline(const PipelineDesc& desc) = 0;
    virtual void destroyPipeline(Pipeline& pipeline) = 0;
    virtual void bindPipeline(Pipeline& pipeline) = 0;

    virtual void setUniform(const String& name, const glm::mat4& matrix) = 0;
    virtual void setUniform(const String& name, const glm::vec4& vec) = 0;
    virtual void setUniform(const String& name, const glm::vec3& vec) = 0;
    virtual void setUniform(const String& name, f32 value) = 0;
    virtual void setUniform(const String& name, i32 value) = 0;

    virtual void bindVertexBuffer(Buffer& buffer) = 0;
    virtual void bindIndexBuffer(Buffer& buffer) = 0;
    virtual void drawIndexed(const DrawIndexedCommand& cmd) = 0;
    virtual void drawIndexedIndirect(Buffer& indirectBuffer, u32 drawCount, u32 stride = 0) = 0;

    virtual void renderImGui() = 0;

    virtual void* getNativeWindow() = 0;
    
    virtual u32 getWindowWidth() const = 0;
    virtual u32 getWindowHeight() const = 0;
};

} // namespace nve::rhi
