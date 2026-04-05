#pragma once

#include "core/Types.hpp"
#include "world/ChunkSection.hpp"
#include <FastNoise/FastNoise.h>

namespace nve::world {

class WorldGenerator {
public:
    WorldGenerator();
    ~WorldGenerator() = default;

    void setSeed(i32 seed);
    void generateSection(ChunkSection& section, i32 chunkX, i32 chunkY, i32 chunkZ);

private:
    FastNoise::SmartNode<FastNoise::Simplex> m_heightNoise;
    FastNoise::SmartNode<FastNoise::FractalFBm> m_fractalNoise;
    
    i32 m_seed = 0;
    float m_terrainScale = 32.0f;
    float m_heightMultiplier = 48.0f;
    i32 m_waterLevel = 16;
};

} // namespace nve::world
