#include "world/ChunkSection.hpp"

namespace nve::world {

/**
 * @brief ChunkSection 构造函数
 */
ChunkSection::ChunkSection() {
    m_blockIds.fill(0);
    m_blockStates.fill(0);
}

void ChunkSection::clear() noexcept {
    m_blockIds.fill(0);
    m_blockStates.fill(0);
    m_isDirty = true;
    m_isLightingDirty = true;
}

} // namespace nve::world
