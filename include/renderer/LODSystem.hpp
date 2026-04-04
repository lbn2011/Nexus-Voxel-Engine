#pragma once

#include "core/Types.hpp"
#include "renderer/ChunkMeshBuilder.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>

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
        std::vector<MeshData> meshes;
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
    
    void updateChunkLOD(const glm::ivec2& chunkPos, const ChunkSection& section, const glm::vec3& cameraPos);
    const MeshData& getChunkMesh(const glm::ivec2& chunkPos, int lod) const;
    
    int getMaxLOD() const;
    const std::vector<LODLevel>& getLODLevels() const;
    
    void clearChunkLOD(const glm::ivec2& chunkPos);
    void clearAllChunkLOD();
};

} // namespace renderer
} // namespace nve