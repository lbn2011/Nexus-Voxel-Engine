#include "world/WorldGenerator.hpp"
#include "core/LogManager.hpp"

namespace nve::world {

WorldGenerator::WorldGenerator() {
    m_heightNoise = FastNoise::New<FastNoise::Simplex>();
    m_fractalNoise = FastNoise::New<FastNoise::FractalFBm>();
    
    m_fractalNoise->SetSource(m_heightNoise);
    m_fractalNoise->SetOctaveCount(4);
    m_fractalNoise->SetGain(0.5f);
    m_fractalNoise->SetLacunarity(2.0f);
    
    NVE_CORE_INFO("WorldGenerator initialized");
}

void WorldGenerator::setSeed(i32 seed) {
    m_seed = seed;
    NVE_CORE_INFO("WorldGenerator seed set to {}", seed);
}

void WorldGenerator::generateSection(ChunkSection& section, i32 chunkX, i32 chunkY, i32 chunkZ) {
    i32 baseX = chunkX * ChunkSection::SIZE_X;
    i32 baseY = chunkY * ChunkSection::SIZE_Y;
    i32 baseZ = chunkZ * ChunkSection::SIZE_Z;
    
    for (u8 y = 0; y < ChunkSection::SIZE_Y; y++) {
        for (u8 z = 0; z < ChunkSection::SIZE_Z; z++) {
            for (u8 x = 0; x < ChunkSection::SIZE_X; x++) {
                f32 worldX = static_cast<f32>(baseX + x) / m_terrainScale;
                f32 worldZ = static_cast<f32>(baseZ + z) / m_terrainScale;
                
                f32 height = m_fractalNoise->GenSingle2D(worldX, worldZ, m_seed);
                f32 terrainHeight = (height + 1.0f) * 0.5f * m_heightMultiplier;
                
                i32 currentY = baseY + y;
                
                if (currentY < static_cast<i32>(terrainHeight)) {
                    if (currentY == static_cast<i32>(terrainHeight) - 1) {
                        section.setBlockId(x, y, z, 2);
                    } else if (currentY > static_cast<i32>(terrainHeight) - 5) {
                        section.setBlockId(x, y, z, 1);
                    } else {
                        section.setBlockId(x, y, z, 3);
                    }
                } else if (currentY < m_waterLevel) {
                    section.setBlockId(x, y, z, 4);
                } else {
                    section.setBlockId(x, y, z, 0);
                }
            }
        }
    }
}

} // namespace nve::world
