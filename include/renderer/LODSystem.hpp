#pragma once

#include "core/Types.hpp"
#include "renderer/ChunkMeshBuilder.hpp"
#include "world/ChunkSection.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>
#include <functional>

namespace std {
    template<> struct hash<glm::ivec2> {
        size_t operator()(const glm::ivec2& vec) const noexcept {
            return hash<int>()(vec.x) ^ (hash<int>()(vec.y) << 1);
        }
    };
}

namespace nve {

namespace renderer {

class LODSystem {
private:
    struct LODLevel {
        int level;
        float distance;
        float resolution;
        
        LODLevel(int level, float distance, float resolution) 
            : level(level), distance(distance), resolution(resolution) {}
    };
    
    std::vector<LODLevel> lodLevels;
    int maxLOD;
    
    struct ChunkLODData {
        std::vector<ChunkMesh> meshes;
        bool needsUpdate;
        
        ChunkLODData() : needsUpdate(false) {}
    };
    
    std::unordered_map<glm::ivec2, ChunkLODData> chunkLODMap;
    
    float getLODDistance(int lod) const;
    float getLODResolution(int lod) const;
    
public:
    LODSystem(int maxLOD = 4);
    
    void addLODLevel(int level, float distance, float resolution);
    int getLODForDistance(float distance) const;
    
    void updateChunkLOD(const glm::ivec2& chunkPos, const world::ChunkSection& section, const glm::vec3& cameraPos);
    const ChunkMesh& getChunkMesh(const glm::ivec2& chunkPos, int lod) const;
    
    int getMaxLOD() const;
    const std::vector<LODLevel>& getLODLevels() const;
    
    void clearChunkLOD(const glm::ivec2& chunkPos);
    void clearAllChunkLOD();
};

} // namespace renderer
} // namespace nve