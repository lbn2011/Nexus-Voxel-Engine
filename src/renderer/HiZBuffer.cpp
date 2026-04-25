#include "renderer/HiZBuffer.hpp"
#include "core/LogManager.hpp"

namespace nve {

namespace renderer {

HiZBuffer::HiZBuffer(int width, int height, int maxLevels)
    : m_width(width), m_height(height), m_maxLevels(maxLevels) {
}

HiZBuffer::~HiZBuffer() {
}

void HiZBuffer::update() {
}

void HiZBuffer::bindDepthTexture() {
}

void HiZBuffer::unbindDepthTexture() {
}

void HiZBuffer::resize(int width, int height) {
    m_width = width;
    m_height = height;
}

void HiZBuffer::debugDraw() {
}

uint32_t HiZBuffer::getDepthTexture() const {
    return 0;
}

uint32_t HiZBuffer::getHiZTexture(int level) const {
    (void) level;
    return 0;
}

int HiZBuffer::getMaxLevels() const {
    return m_maxLevels;
}

} // namespace renderer
} // namespace nve
