#pragma once

#include "core/Types.hpp"
#include "rhi/IRHI.hpp"
#include "world/ChunkSection.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <queue>
#include <unordered_set>

namespace nve {

namespace renderer {

struct ivec2_hash {
    size_t operator()(const glm::ivec2& v) const {
        return (static_cast<size_t>(v.x) << 32) | static_cast<u32>(v.y);
    }
};

class OcclusionCulling {
private:
    struct VisibilityEncoding {
        static constexpr int MAX_DISTANCE = 32;
        static constexpr int MAX_ENCODING = (1 << 24) - 1;
        
        int x, z;
        int distance;
        int encoding;
        
        VisibilityEncoding(int x, int z, int distance, int encoding)
            : x(x), z(z), distance(distance), encoding(encoding) {}
        
        bool operator==(const VisibilityEncoding& other) const {
            return x == other.x && z == other.z && distance == other.distance;
        }
    };
    
    struct VisibilityEncodingHash {
        size_t operator()(const VisibilityEncoding& encoding) const {
            size_t hash = 0;
            hash = hash * 31 + encoding.x;
            hash = hash * 31 + encoding.z;
            hash = hash * 31 + encoding.distance;
            return hash;
        }
    };
    
    std::unordered_set<VisibilityEncoding, VisibilityEncodingHash> visibilityCache;
    std::queue<glm::ivec2> bfsQueue;
    std::vector<glm::ivec2> visibleChunks;
    
    struct Frustum {
        glm::vec4 planes[6]; // 近、远、左、右、上、下
        
        void update(const glm::mat4& viewProj);
        bool contains(const glm::vec3& point) const;
        bool contains(const glm::vec3& center, float radius) const;
    };
    
    Frustum frustum;
    
    float renderDistance;
    int maxChunksPerFrame;
    
    bool isChunkVisible(int chunkX, int chunkZ, const glm::vec3& cameraPos);
    void bfsSearch(int startX, int startZ, const glm::vec3& cameraPos);
    
public:
    OcclusionCulling(float renderDistance = 32.0f, int maxChunksPerFrame = 100);
    
    void update(const glm::vec3& cameraPos, const glm::mat4& viewProj);
    const std::vector<glm::ivec2>& getVisibleChunks() const;
    
    void setRenderDistance(float distance);
    float getRenderDistance() const;
    
    void clearCache();
};

} // namespace renderer
} // namespace nve