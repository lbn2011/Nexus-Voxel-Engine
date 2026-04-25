#pragma once

#include "core/Types.hpp"
#include "rhi/IRHI.hpp"
#include <glm/glm.hpp>
#include <vector>

namespace nve {

namespace renderer {

class HiZBuffer {
private:
    int m_width;
    int m_height;
    int m_maxLevels;

public:
    HiZBuffer(int width, int height, int maxLevels = 8);
    ~HiZBuffer();

    void update();
    void bindDepthTexture();
    void unbindDepthTexture();

    [[nodiscard]] uint32_t getDepthTexture() const;
    [[nodiscard]] uint32_t getHiZTexture(int level) const;
    [[nodiscard]] int getMaxLevels() const;

    void resize(int width, int height);
    void debugDraw();
};

} // namespace renderer
} // namespace nve
