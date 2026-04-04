#include "renderer/HiZBuffer.hpp"
#include "core/LogManager.hpp"
#include <glad/glad.h>

namespace nve {

namespace renderer {

/**
 * @brief HiZ 缓冲构造函数
 * @param width 基础宽度
 * @param height 基础高度
 * @param maxLevels 最大层级数
 */
HiZBuffer::HiZBuffer(int width, int height, int maxLevels) 
    : maxLevels(maxLevels), baseWidth(width), baseHeight(height) {
    createTextures();
    createFramebuffers();
    createShaders();
}

/**
 * @brief HiZ 缓冲析构函数
 * 清理所有 OpenGL 资源
 */
HiZBuffer::~HiZBuffer() {
    // 清理资源
    glDeleteTextures(1, &depthTexture);
    glDeleteFramebuffers(1, &depthFramebuffer);
    
    for (const auto& level : levels) {
        glDeleteTextures(1, &level.texture);
        glDeleteFramebuffers(1, &level.framebuffer);
    }
    
    if (downsampleShader) {
        delete downsampleShader;
    }
    if (debugShader) {
        delete debugShader;
    }
}

/**
 * @brief 创建深度纹理和 HiZ 层级纹理
 */
void HiZBuffer::createTextures() {
    // 创建基础深度纹理
    glGenTextures(1, &depthTexture);
    glBindTexture(GL_TEXTURE_2D, depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, baseWidth, baseHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // 创建 HiZ 层级纹理
    int currentWidth = baseWidth;
    int currentHeight = baseHeight;
    
    for (int i = 0; i < maxLevels; ++i) {
        HiZLevel level;
        level.width = currentWidth / 2;
        level.height = currentHeight / 2;
        
        if (level.width < 1 || level.height < 1) {
            break;
        }
        
        glGenTextures(1, &level.texture);
        glBindTexture(GL_TEXTURE_2D, level.texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, level.width, level.height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
        
        levels.push_back(level);
        
        currentWidth = level.width;
        currentHeight = level.height;
    }
}

/**
 * @brief 创建帧缓冲对象
 */
void HiZBuffer::createFramebuffers() {
    // 创建基础深度帧缓冲
    glGenFramebuffers(1, &depthFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, depthFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // 创建 HiZ 层级帧缓冲
    for (auto& level : levels) {
        glGenFramebuffers(1, &level.framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, level.framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, level.texture, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

/**
 * @brief 创建着色器
 */
void HiZBuffer::createShaders() {
    // 简化实现，实际需要创建真正的着色器
    // downsampleShader = new ShaderProgram(vertexShaderSource, fragmentShaderSource);
    // debugShader = new ShaderProgram(vertexShaderSource, debugFragmentShaderSource);
}

/**
 * @brief 更新 HiZ 缓冲
 * 从基础深度纹理开始，逐级下采样生成层级深度纹理
 */
void HiZBuffer::update() {
    // 从基础深度纹理开始，逐级下采样
    GLuint currentTexture = depthTexture;
    
    for (int i = 0; i < levels.size(); ++i) {
        const HiZLevel& level = levels[i];
        
        // 绑定当前层级的帧缓冲
        glBindFramebuffer(GL_FRAMEBUFFER, level.framebuffer);
        glViewport(0, 0, level.width, level.height);
        
        // 绑定上一级的纹理作为输入
        glBindTexture(GL_TEXTURE_2D, currentTexture);
        
        // 执行下采样（简化实现）
        // 实际需要使用着色器进行下采样
        
        // 解绑
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        
        // 更新当前纹理为当前层级的纹理
        currentTexture = level.texture;
    }
    
    // 恢复视口
    glViewport(0, 0, baseWidth, baseHeight);
}

/**
 * @brief 绑定深度纹理
 */
void HiZBuffer::bindDepthTexture() {
    glBindTexture(GL_TEXTURE_2D, depthTexture);
}

/**
 * @brief 解绑深度纹理
 */
void HiZBuffer::unbindDepthTexture() {
    glBindTexture(GL_TEXTURE_2D, 0);
}

/**
 * @brief 获取深度纹理
 * @return 深度纹理 ID
 */
GLuint HiZBuffer::getDepthTexture() const {
    return depthTexture;
}

/**
 * @brief 获取指定层级的 HiZ 纹理
 * @param level 层级
 * @return HiZ 纹理 ID
 */
GLuint HiZBuffer::getHiZTexture(int level) const {
    if (level >= 0 && level < levels.size()) {
        return levels[level].texture;
    }
    return 0;
}

/**
 * @brief 获取最大层级数
 * @return 最大层级数
 */
int HiZBuffer::getMaxLevels() const {
    return maxLevels;
}

/**
 * @brief 调整 HiZ 缓冲大小
 * @param width 新宽度
 * @param height 新高度
 */
void HiZBuffer::resize(int width, int height) {
    baseWidth = width;
    baseHeight = height;
    
    // 清理旧资源
    glDeleteTextures(1, &depthTexture);
    glDeleteFramebuffers(1, &depthFramebuffer);
    
    for (const auto& level : levels) {
        glDeleteTextures(1, &level.texture);
        glDeleteFramebuffers(1, &level.framebuffer);
    }
    levels.clear();
    
    // 创建新资源
    createTextures();
    createFramebuffers();
}

/**
 * @brief 调试绘制 HiZ 纹理
 */
void HiZBuffer::debugDraw() {
    // 简化实现，实际需要渲染 HiZ 纹理到屏幕
}

} // namespace renderer
} // namespace nve