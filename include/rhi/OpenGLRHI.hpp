#pragma once

#include "rhi/IRHI.hpp"
#include "core/LogManager.hpp"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <vector>
#include <unordered_map>

struct GLFWwindow;

namespace nve::rhi {

class OpenGLRHI : public IRHI {
public:
    OpenGLRHI();
    ~OpenGLRHI() override;

    bool initialize(const RHIConfig& config) override;
    void shutdown() override;

    void beginFrame() override;
    void endFrame() override;

    bool shouldClose() override;
    void pollEvents() override;
    void setClearColor(const glm::vec4& color) override;

    Result<Buffer, RHIError> createBuffer(const BufferDesc& desc) override;
    void destroyBuffer(Buffer& buffer) override;
    void updateBuffer(Buffer& buffer, const void* data, usize size, usize offset = 0) override;

    Result<Shader, RHIError> createShader(const ShaderDesc& desc) override;
    void destroyShader(Shader& shader) override;

    Result<Pipeline, RHIError> createPipeline(const PipelineDesc& desc) override;
    void destroyPipeline(Pipeline& pipeline) override;
    void bindPipeline(Pipeline& pipeline) override;

    void setUniform(const String& name, const glm::mat4& matrix) override;
    void setUniform(const String& name, const glm::vec4& vec) override;
    void setUniform(const String& name, const glm::vec3& vec) override;
    void setUniform(const String& name, f32 value) override;
    void setUniform(const String& name, i32 value) override;

    void bindVertexBuffer(Buffer& buffer) override;
    void bindIndexBuffer(Buffer& buffer) override;
    void drawIndexed(const DrawIndexedCommand& cmd) override;
    void drawIndexedIndirect(Buffer& indirectBuffer, u32 drawCount, u32 stride = 0) override;

    void renderImGui() override;

    void* getNativeWindow() override { return m_window; }
    
    u32 getWindowWidth() const override { return m_windowWidth; }
    u32 getWindowHeight() const override { return m_windowHeight; }

private:
    static void glfwErrorCallback(int error, const char* description);
    static void glfwFramebufferSizeCallback(GLFWwindow* window, int width, int height);
    void checkGLError(const char* context);

    GLFWwindow* m_window = nullptr;
    glm::vec4 m_clearColor = glm::vec4(0.1f, 0.1f, 0.1f, 1.0f);
    u32 m_currentProgram = 0;
    u32 m_vao = 0;
    u32 m_windowWidth = 0;
    u32 m_windowHeight = 0;

    std::unordered_map<u64, GLuint> m_bufferMap;
    std::unordered_map<u64, GLuint> m_shaderMap;
    std::unordered_map<u64, GLuint> m_pipelineMap;
    u64 m_nextHandle = 1;

    bool m_initialized = false;
};

} // namespace nve::rhi
