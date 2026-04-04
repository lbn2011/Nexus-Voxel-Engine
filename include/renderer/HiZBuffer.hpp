#pragma once

#include "core/Types.hpp"
#include "renderer/IRHI.hpp"
#include <glm/glm.hpp>
#include <vector>

namespace nve {

namespace renderer {

class HiZBuffer {
private:
    struct HiZLevel {
        GLuint texture;
        GLuint framebuffer;
        int width;
        int height;
    };
    
    std::vector<HiZLevel> levels;
    int maxLevels;
    int baseWidth;
    int baseHeight;
    
    GLuint depthTexture;
    GLuint depthFramebuffer;
    
    ShaderProgram* downsampleShader;
    ShaderProgram* debugShader;
    
    void createTextures();
    void createFramebuffers();
    void createShaders();
    
public:
    HiZBuffer(int width, int height, int maxLevels = 8);
    ~HiZBuffer();
    
    void update();
    void bindDepthTexture();
    void unbindDepthTexture();
    
    GLuint getDepthTexture() const;
    GLuint getHiZTexture(int level) const;
    int getMaxLevels() const;
    
    void resize(int width, int height);
    void debugDraw();
};

} // namespace renderer
} // namespace nve