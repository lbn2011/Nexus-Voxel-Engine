#include "rhi/OpenGLRHI.hpp"
#include "renderer/ChunkMeshBuilder.hpp"

namespace nve::rhi {

/**
 * @brief OpenGLRHI 构造函数
 */
OpenGLRHI::OpenGLRHI() {
}

/**
 * @brief OpenGLRHI 析构函数
 */
OpenGLRHI::~OpenGLRHI() {
    if (m_initialized) {
        shutdown();
    }
}

/**
 * @brief GLFW 错误回调函数
 * @param error 错误代码
 * @param description 错误描述
 */
void OpenGLRHI::glfwErrorCallback(int error, const char* description) {
    NVE_RENDER_ERROR("GLFW Error ({}): {}", error, description);
}

/**
 * @brief GLFW 帧缓冲大小回调函数
 * @param window 窗口
 * @param width 宽度
 * @param height 高度
 */
void OpenGLRHI::glfwFramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    OpenGLRHI* rhi = static_cast<OpenGLRHI*>(glfwGetWindowUserPointer(window));
    if (rhi) {
        rhi->m_windowWidth = static_cast<u32>(width);
        rhi->m_windowHeight = static_cast<u32>(height);
        glViewport(0, 0, width, height);
    }
}

/**
 * @brief 检查 OpenGL 错误
 * @param context 上下文
 */
void OpenGLRHI::checkGLError(const char* context) {
    GLenum error;
    while ((error = glGetError()) != GL_NO_ERROR) {
        NVE_RENDER_ERROR("OpenGL Error in {}: 0x{:x}", context, error);
    }
}

/**
 * @brief 初始化 OpenGL RHI
 * @param config 配置
 * @return 是否成功
 */
bool OpenGLRHI::initialize(const RHIConfig& config) {
    if (m_initialized) {
        NVE_RENDER_WARN("OpenGLRHI already initialized!");
        return true;
    }

    NVE_RENDER_INFO("Initializing OpenGL RHI...");

    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit()) {
        NVE_RENDER_ERROR("Failed to initialize GLFW!");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    m_window = glfwCreateWindow(
        static_cast<int>(config.windowWidth),
        static_cast<int>(config.windowHeight),
        config.windowTitle.c_str(),
        nullptr,
        nullptr
    );

    if (!m_window) {
        NVE_RENDER_ERROR("Failed to create GLFW window!");
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        NVE_RENDER_ERROR("Failed to initialize GLAD!");
        glfwDestroyWindow(m_window);
        glfwTerminate();
        return false;
    }

    glfwSwapInterval(config.enableVSync ? 1 : 0);

    // Set initial window size
    m_windowWidth = config.windowWidth;
    m_windowHeight = config.windowHeight;

    // Set user pointer and callbacks
    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, glfwFramebufferSizeCallback);

    // Set initial viewport
    glViewport(0, 0, static_cast<GLsizei>(m_windowWidth), static_cast<GLsizei>(m_windowHeight));

    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(m_window, true);
    ImGui_ImplOpenGL3_Init("#version 450");

    NVE_RENDER_INFO("OpenGL RHI initialized successfully!");
    NVE_RENDER_INFO("OpenGL Version: {}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    NVE_RENDER_INFO("Renderer: {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    m_initialized = true;
    return true;
}

/**
 * @brief 关闭 OpenGL RHI
 */
void OpenGLRHI::shutdown() {
    if (!m_initialized) {
        return;
    }

    NVE_RENDER_INFO("Shutting down OpenGL RHI...");

    // Shutdown ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    for (auto& [handle, glHandle] : m_pipelineMap) {
        glDeleteProgram(glHandle);
    }
    m_pipelineMap.clear();

    for (auto& [handle, glHandle] : m_shaderMap) {
        glDeleteShader(glHandle);
    }
    m_shaderMap.clear();

    for (auto& [handle, glHandle] : m_bufferMap) {
        glDeleteBuffers(1, &glHandle);
    }
    m_bufferMap.clear();

    if (m_vao) {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }

    if (m_window) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }

    glfwTerminate();
    m_initialized = false;
    m_currentProgram = 0;

    NVE_RENDER_INFO("OpenGL RHI shut down successfully!");
}

/**
 * @brief 开始帧
 */
void OpenGLRHI::beginFrame() {
    glfwPollEvents();

    // Start ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    glClearColor(m_clearColor.r, m_clearColor.g, m_clearColor.b, m_clearColor.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
}

/**
 * @brief 结束帧
 */
void OpenGLRHI::endFrame() {
    // Render ImGui
    renderImGui();

    glfwSwapBuffers(m_window);
    checkGLError("endFrame");
}

/**
 * @brief 检查窗口是否应该关闭
 * @return 是否应该关闭
 */
bool OpenGLRHI::shouldClose() {
    return glfwWindowShouldClose(m_window);
}

/**
 * @brief 轮询事件
 */
void OpenGLRHI::pollEvents() {
    glfwPollEvents();
}

/**
 * @brief 设置清除颜色
 * @param color 清除颜色
 */
void OpenGLRHI::setClearColor(const glm::vec4& color) {
    m_clearColor = color;
}

/**
 * @brief 创建缓冲
 * @param desc 缓冲描述
 * @return 缓冲
 */
Result<Buffer, RHIError> OpenGLRHI::createBuffer(const BufferDesc& desc) {
    Buffer buffer;
    buffer.type = desc.type;
    buffer.size = desc.size;
    buffer.handle = m_nextHandle++;

    GLenum glType;
    switch (desc.type) {
        case BufferType::Vertex: glType = GL_ARRAY_BUFFER; break;
        case BufferType::Index: glType = GL_ELEMENT_ARRAY_BUFFER; break;
        case BufferType::Uniform: glType = GL_UNIFORM_BUFFER; break;
        case BufferType::Storage: glType = GL_SHADER_STORAGE_BUFFER; break;
        case BufferType::Indirect: glType = GL_DRAW_INDIRECT_BUFFER; break;
        default: glType = GL_ARRAY_BUFFER; break;
    }

    GLuint glBuffer;
    glGenBuffers(1, &glBuffer);
    glBindBuffer(glType, glBuffer);
    glBufferData(glType, desc.size, desc.data, GL_STATIC_DRAW);

    m_bufferMap[buffer.handle] = glBuffer;

    checkGLError("createBuffer");
    NVE_RENDER_DEBUG("Created buffer: {} (size: {})", desc.debugName, desc.size);

    return buffer;
}

/**
 * @brief 销毁缓冲
 * @param buffer 缓冲
 */
void OpenGLRHI::destroyBuffer(Buffer& buffer) {
    auto it = m_bufferMap.find(buffer.handle);
    if (it != m_bufferMap.end()) {
        glDeleteBuffers(1, &it->second);
        m_bufferMap.erase(it);
    }
    buffer.handle = 0;
}

/**
 * @brief 更新缓冲
 * @param buffer 缓冲
 * @param data 数据
 * @param size 大小
 * @param offset 偏移
 */
void OpenGLRHI::updateBuffer(Buffer& buffer, const void* data, usize size, usize offset) {
    auto it = m_bufferMap.find(buffer.handle);
    if (it != m_bufferMap.end()) {
        GLenum glType;
        switch (buffer.type) {
            case BufferType::Vertex: glType = GL_ARRAY_BUFFER; break;
            case BufferType::Index: glType = GL_ELEMENT_ARRAY_BUFFER; break;
            case BufferType::Uniform: glType = GL_UNIFORM_BUFFER; break;
            case BufferType::Storage: glType = GL_SHADER_STORAGE_BUFFER; break;
            case BufferType::Indirect: glType = GL_DRAW_INDIRECT_BUFFER; break;
            default: glType = GL_ARRAY_BUFFER; break;
        }
        glBindBuffer(glType, it->second);
        glBufferSubData(glType, offset, size, data);
    }
    checkGLError("updateBuffer");
}

/**
 * @brief 创建着色器
 * @param desc 着色器描述
 * @return 着色器
 */
Result<Shader, RHIError> OpenGLRHI::createShader(const ShaderDesc& desc) {
    Shader shader;
    shader.type = desc.type;
    shader.handle = m_nextHandle++;

    GLenum glType;
    switch (desc.type) {
        case ShaderType::Vertex: glType = GL_VERTEX_SHADER; break;
        case ShaderType::Fragment: glType = GL_FRAGMENT_SHADER; break;
        case ShaderType::Compute: glType = GL_COMPUTE_SHADER; break;
        default: return std::unexpected(RHIError::ShaderCompilationFailed);
    }

    GLuint glShader = glCreateShader(glType);
    const char* source = desc.source.c_str();
    glShaderSource(glShader, 1, &source, nullptr);
    glCompileShader(glShader);

    GLint success;
    glGetShaderiv(glShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(glShader, 512, nullptr, infoLog);
        NVE_RENDER_ERROR("Shader compilation failed ({}):\n{}", desc.debugName, infoLog);
        glDeleteShader(glShader);
        return std::unexpected(RHIError::ShaderCompilationFailed);
    }

    m_shaderMap[shader.handle] = glShader;
    checkGLError("createShader");
    NVE_RENDER_DEBUG("Created shader: {}", desc.debugName);

    return shader;
}

/**
 * @brief 销毁着色器
 * @param shader 着色器
 */
void OpenGLRHI::destroyShader(Shader& shader) {
    auto it = m_shaderMap.find(shader.handle);
    if (it != m_shaderMap.end()) {
        glDeleteShader(it->second);
        m_shaderMap.erase(it);
    }
    shader.handle = 0;
}

/**
 * @brief 创建管道
 * @param desc 管道描述
 * @return 管道
 */
Result<Pipeline, RHIError> OpenGLRHI::createPipeline(const PipelineDesc& desc) {
    Pipeline pipeline;
    pipeline.handle = m_nextHandle++;

    GLuint program = glCreateProgram();

    Shader vertexShader;
    Shader fragmentShader;

    {
        ShaderDesc vsDesc;
        vsDesc.type = ShaderType::Vertex;
        vsDesc.source = desc.vertexShaderSource;
        vsDesc.debugName = desc.debugName + "_vs";
        auto vsResult = createShader(vsDesc);
        if (!vsResult) {
            glDeleteProgram(program);
            return std::unexpected(vsResult.error());
        }
        vertexShader = *vsResult;
    }

    {
        ShaderDesc fsDesc;
        fsDesc.type = ShaderType::Fragment;
        fsDesc.source = desc.fragmentShaderSource;
        fsDesc.debugName = desc.debugName + "_fs";
        auto fsResult = createShader(fsDesc);
        if (!fsResult) {
            destroyShader(vertexShader);
            glDeleteProgram(program);
            return std::unexpected(fsResult.error());
        }
        fragmentShader = *fsResult;
    }

    glAttachShader(program, m_shaderMap[vertexShader.handle]);
    glAttachShader(program, m_shaderMap[fragmentShader.handle]);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        NVE_RENDER_ERROR("Program linking failed ({}):\n{}", desc.debugName, infoLog);
        destroyShader(vertexShader);
        destroyShader(fragmentShader);
        glDeleteProgram(program);
        return std::unexpected(RHIError::ShaderCompilationFailed);
    }

    m_pipelineMap[pipeline.handle] = program;
    checkGLError("createPipeline");
    NVE_RENDER_DEBUG("Created pipeline: {}", desc.debugName);

    return pipeline;
}

/**
 * @brief 销毁管道
 * @param pipeline 管道
 */
void OpenGLRHI::destroyPipeline(Pipeline& pipeline) {
    auto it = m_pipelineMap.find(pipeline.handle);
    if (it != m_pipelineMap.end()) {
        glDeleteProgram(it->second);
        m_pipelineMap.erase(it);
    }
    pipeline.handle = 0;
}

/**
 * @brief 绑定管道
 * @param pipeline 管道
 */
void OpenGLRHI::bindPipeline(Pipeline& pipeline) {
    auto it = m_pipelineMap.find(pipeline.handle);
    if (it != m_pipelineMap.end()) {
        m_currentProgram = it->second;
        glUseProgram(m_currentProgram);
    }
    checkGLError("bindPipeline");
}

/**
 * @brief 设置矩阵 uniform
 * @param name 名称
 * @param matrix 矩阵
 */
void OpenGLRHI::setUniform(const String& name, const glm::mat4& matrix) {
    if (m_currentProgram) {
        GLint location = glGetUniformLocation(m_currentProgram, name.c_str());
        glUniformMatrix4fv(location, 1, GL_FALSE, &matrix[0][0]);
    }
}

/**
 * @brief 设置 vec4 uniform
 * @param name 名称
 * @param vec 向量
 */
void OpenGLRHI::setUniform(const String& name, const glm::vec4& vec) {
    if (m_currentProgram) {
        GLint location = glGetUniformLocation(m_currentProgram, name.c_str());
        glUniform4fv(location, 1, &vec[0]);
    }
}

/**
 * @brief 设置 float uniform
 * @param name 名称
 * @param value 值
 */
void OpenGLRHI::setUniform(const String& name, f32 value) {
    if (m_currentProgram) {
        GLint location = glGetUniformLocation(m_currentProgram, name.c_str());
        glUniform1f(location, value);
    }
}

/**
 * @brief 设置 int uniform
 * @param name 名称
 * @param value 值
 */
void OpenGLRHI::setUniform(const String& name, i32 value) {
    if (m_currentProgram) {
        GLint location = glGetUniformLocation(m_currentProgram, name.c_str());
        glUniform1i(location, value);
    }
}

/**
 * @brief 设置 vec3 uniform
 * @param name 名称
 * @param vec 向量
 */
void OpenGLRHI::setUniform(const String& name, const glm::vec3& vec) {
    if (m_currentProgram) {
        GLint location = glGetUniformLocation(m_currentProgram, name.c_str());
        glUniform3fv(location, 1, &vec[0]);
    }
}

/**
 * @brief 绑定顶点缓冲
 * @param buffer 缓冲
 */
void OpenGLRHI::bindVertexBuffer(Buffer& buffer) {
    auto it = m_bufferMap.find(buffer.handle);
    if (it != m_bufferMap.end()) {
        glBindBuffer(GL_ARRAY_BUFFER, it->second);
        
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(renderer::BlockVertex), (void*)offsetof(renderer::BlockVertex, position));
        
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(renderer::BlockVertex), (void*)offsetof(renderer::BlockVertex, normal));
        
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(renderer::BlockVertex), (void*)offsetof(renderer::BlockVertex, uv));
        
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(renderer::BlockVertex), (void*)offsetof(renderer::BlockVertex, color));
    }
    checkGLError("bindVertexBuffer");
}

/**
 * @brief 绑定索引缓冲
 * @param buffer 缓冲
 */
void OpenGLRHI::bindIndexBuffer(Buffer& buffer) {
    auto it = m_bufferMap.find(buffer.handle);
    if (it != m_bufferMap.end()) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, it->second);
    }
    checkGLError("bindIndexBuffer");
}

/**
 * @brief 绘制索引
 * @param cmd 绘制命令
 */
void OpenGLRHI::drawIndexed(const DrawIndexedCommand& cmd) {
    glDrawElementsInstancedBaseVertexBaseInstance(
        GL_TRIANGLES,
        cmd.indexCount,
        GL_UNSIGNED_INT,
        (void*)(cmd.firstIndex * sizeof(u32)),
        cmd.instanceCount,
        cmd.vertexOffset,
        cmd.firstInstance
    );
    checkGLError("drawIndexed");
}

/**
 * @brief 间接绘制索引
 * @param indirectBuffer 间接缓冲
 * @param drawCount 绘制数量
 * @param stride 步长
 */
void OpenGLRHI::drawIndexedIndirect(Buffer& indirectBuffer, u32 drawCount, u32 stride) {
    auto it = m_bufferMap.find(indirectBuffer.handle);
    if (it != m_bufferMap.end()) {
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, it->second);
        glMultiDrawElementsIndirect(
            GL_TRIANGLES,
            GL_UNSIGNED_INT,
            nullptr,
            drawCount,
            stride == 0 ? sizeof(DrawIndexedCommand) : stride
        );
    }
    checkGLError("drawIndexedIndirect");
}

/**
 * @brief 渲染 ImGui
 */
void OpenGLRHI::renderImGui() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace nve::rhi
