#pragma once

#include "core/Types.hpp"
#include "core/SWMRNibbleArray.hpp"
#include <array>

namespace nve::world {

class ChunkSection {
public:
    static constexpr u32 SIZE_X = 16;
    static constexpr u32 SIZE_Y = 16;
    static constexpr u32 SIZE_Z = 16;
    static constexpr u32 BLOCK_COUNT = SIZE_X * SIZE_Y * SIZE_Z;

    ChunkSection();

    [[nodiscard]] constexpr u8 getBlockId(u8 x, u8 y, u8 z) const noexcept {
        return m_blockIds[index(x, y, z)];
    }

    constexpr void setBlockId(u8 x, u8 y, u8 z, u8 id) noexcept {
        m_blockIds[index(x, y, z)] = id;
        m_isDirty = true;
    }

    [[nodiscard]] bool isDirty() const noexcept { return m_isDirty; }
    void setDirty(bool dirty) noexcept { m_isDirty = dirty; }

    [[nodiscard]] bool isLightingDirty() const noexcept { return m_isLightingDirty; }
    void setLightingDirty(bool dirty) noexcept { m_isLightingDirty = dirty; }

    // 光照相关方法
    [[nodiscard]] SWMRNibbleArray& getBlockLight() noexcept { return m_blockLight; }
    [[nodiscard]] const SWMRNibbleArray& getBlockLight() const noexcept { return m_blockLight; }
    
    [[nodiscard]] SWMRNibbleArray& getSkyLight() noexcept { return m_skyLight; }
    [[nodiscard]] const SWMRNibbleArray& getSkyLight() const noexcept { return m_skyLight; }

    void clear() noexcept;

private:
    [[nodiscard]] constexpr static u32 index(u8 x, u8 y, u8 z) noexcept {
        // Ensure coordinates are within bounds
        x = x % SIZE_X;
        y = y % SIZE_Y;
        z = z % SIZE_Z;
        return static_cast<u32>(y) * SIZE_X * SIZE_Z + 
               static_cast<u32>(z) * SIZE_X + 
               static_cast<u32>(x);
    }

    Array<u8, BLOCK_COUNT> m_blockIds;
    Array<u8, BLOCK_COUNT> m_blockStates;
    SWMRNibbleArray m_blockLight; // 方块光照
    SWMRNibbleArray m_skyLight;  // 天空光照
    
    bool m_isDirty = true;
    bool m_isLightingDirty = true;
};

} // namespace nve::world
