#include "renderer/OcclusionCulling.hpp"
#include "core/LogManager.hpp"

namespace nve {

namespace renderer {

void OcclusionCulling::Frustum::update(const glm::mat4& viewProj) {
    // 提取视锥体平面
    // 近平面
    planes[0] = glm::vec4(viewProj[0][3] + viewProj[0][2],
                         viewProj[1][3] + viewProj[1][2],
                         viewProj[2][3] + viewProj[2][2],
                         viewProj[3][3] + viewProj[3][2]);
    
    // 远平面
    planes[1] = glm::vec4(viewProj[0][3] - viewProj[0][2],
                         viewProj[1][3] - viewProj[1][2],
                         viewProj[2][3] - viewProj[2][2],
                         viewProj[3][3] - viewProj[3][2]);
    
    // 左平面
    planes[2] = glm::vec4(viewProj[0][3] + viewProj[0][0],
                         viewProj[1][3] + viewProj[1][0],
                         viewProj[2][3] + viewProj[2][0],
                         viewProj[3][3] + viewProj[3][0]);
    
    // 右平面
    planes[3] = glm::vec4(viewProj[0][3] - viewProj[0][0],
                         viewProj[1][3] - viewProj[1][0],
                         viewProj[2][3] - viewProj[2][0],
                         viewProj[3][3] - viewProj[3][0]);
    
    // 上平面
    planes[4] = glm::vec4(viewProj[0][3] - viewProj[0][1],
                         viewProj[1][3] - viewProj[1][1],
                         viewProj[2][3] - viewProj[2][1],
                         viewProj[3][3] - viewProj[3][1]);
    
    // 下平面
    planes[5] = glm::vec4(viewProj[0][3] + viewProj[0][1],
                         viewProj[1][3] + viewProj[1][1],
                         viewProj[2][3] + viewProj[2][1],
                         viewProj[3][3] + viewProj[3][1]);
    
    // 归一化平面
    for (int i = 0; i < 6; ++i) {
        float length = glm::length(glm::vec3(planes[i]));
        planes[i] /= length;
    }
}

bool OcclusionCulling::Frustum::contains(const glm::vec3& point) const {
    for (int i = 0; i < 6; ++i) {
        if (glm::dot(glm::vec3(planes[i]), point) + planes[i].w < 0) {
            return false;
        }
    }
    return true;
}

bool OcclusionCulling::Frustum::contains(const glm::vec3& center, float radius) const {
    for (int i = 0; i < 6; ++i) {
        float distance = glm::dot(glm::vec3(planes[i]), center) + planes[i].w;
        if (distance < -radius) {
            return false;
        }
    }
    return true;
}

OcclusionCulling::OcclusionCulling(float renderDistance, int maxChunksPerFrame) 
    : renderDistance(renderDistance),
      maxChunksPerFrame(maxChunksPerFrame) {
}

bool OcclusionCulling::isChunkVisible(int chunkX, int chunkZ, const glm::vec3& cameraPos) {
    // 计算区块中心位置
    glm::vec3 chunkCenter(chunkX * 16 + 8, 64, chunkZ * 16 + 8);
    
    // 检查距离
    float distance = glm::distance(cameraPos, chunkCenter);
    if (distance > renderDistance * 16) {
        return false;
    }
    
    // 检查视锥体
    if (!frustum.contains(chunkCenter, 16 * glm::sqrt(3.0f) / 2.0f)) {
        return false;
    }
    
    // 检查可见性编码缓存
    int dist = static_cast<int>(distance / 16);
    VisibilityEncoding encoding(chunkX, chunkZ, dist, 0);
    if (visibilityCache.count(encoding)) {
        return true;
    }
    
    return true;
}

void OcclusionCulling::bfsSearch(int startX, int startZ, const glm::vec3& cameraPos) {
    std::unordered_set<glm::ivec2, FastHash<glm::ivec2>> visited;
    bfsQueue.push(glm::ivec2(startX, startZ));
    visited.insert(glm::ivec2(startX, startZ));
    
    int chunksProcessed = 0;
    
    while (!bfsQueue.empty() && chunksProcessed < maxChunksPerFrame) {
        glm::ivec2 chunk = bfsQueue.front();
        bfsQueue.pop();
        
        if (isChunkVisible(chunk.x, chunk.y, cameraPos)) {
            visibleChunks.push_back(chunk);
            chunksProcessed++;
            
            // 向八个方向扩展
            const glm::ivec2 directions[] = {
                {1, 0}, {-1, 0}, {0, 1}, {0, -1},
                {1, 1}, {-1, 1}, {1, -1}, {-1, -1}
            };
            
            for (const auto& dir : directions) {
                glm::ivec2 newChunk = chunk + dir;
                if (!visited.count(newChunk)) {
                    bfsQueue.push(newChunk);
                    visited.insert(newChunk);
                }
            }
        }
    }
    
    // 清空队列
    while (!bfsQueue.empty()) {
        bfsQueue.pop();
    }
}

void OcclusionCulling::update(const glm::vec3& cameraPos, const glm::mat4& viewProj) {
    // 更新视锥体
    frustum.update(viewProj);
    
    // 清空可见区块列表
    visibleChunks.clear();
    
    // 计算相机所在区块
    int cameraChunkX = static_cast<int>(std::floor(cameraPos.x / 16));
    int cameraChunkZ = static_cast<int>(std::floor(cameraPos.z / 16));
    
    // 执行 BFS 搜索
    bfsSearch(cameraChunkX, cameraChunkZ, cameraPos);
    
    // 更新可见性缓存
    for (const auto& chunk : visibleChunks) {
        float distance = glm::distance(cameraPos, glm::vec3(chunk.x * 16 + 8, 64, chunk.y * 16 + 8));
        int dist = static_cast<int>(distance / 16);
        VisibilityEncoding encoding(chunk.x, chunk.y, dist, 0);
        visibilityCache.insert(encoding);
    }
    
    // 清理过期缓存
    if (visibilityCache.size() > 10000) {
        clearCache();
    }
}

const std::vector<glm::ivec2>& OcclusionCulling::getVisibleChunks() const {
    return visibleChunks;
}

void OcclusionCulling::setRenderDistance(float distance) {
    renderDistance = distance;
    clearCache();
}

float OcclusionCulling::getRenderDistance() const {
    return renderDistance;
}

void OcclusionCulling::clearCache() {
    visibilityCache.clear();
}

} // namespace renderer
} // namespace nve