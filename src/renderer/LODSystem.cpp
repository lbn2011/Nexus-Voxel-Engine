#include "renderer/LODSystem.hpp"
#include "core/LogManager.hpp"

namespace nve {

namespace renderer {

/**
 * @brief LOD 系统构造函数
 * @param maxLOD 最大 LOD 层级
 */
LODSystem::LODSystem(int maxLOD) : maxLOD(maxLOD) {
    // 默认 LOD 层级
    addLODLevel(0, 0.0f, 1.0f);      // 最高细节
    addLODLevel(1, 16.0f, 0.5f);     // 中等细节
    addLODLevel(2, 32.0f, 0.25f);    // 低细节
    addLODLevel(3, 64.0f, 0.125f);   // 最低细节
}

/**
 * @brief 添加 LOD 层级
 * @param level LOD 层级
 * @param distance 触发距离
 * @param resolution 分辨率比例
 */
void LODSystem::addLODLevel(int level, float distance, float resolution) {
    lodLevels.emplace_back(level, distance, resolution);
}

/**
 * @brief 根据距离获取对应的 LOD 层级
 * @param distance 距离
 * @return LOD 层级
 */
int LODSystem::getLODForDistance(float distance) const {
    for (int i = lodLevels.size() - 1; i >= 0; --i) {
        if (distance >= lodLevels[i].distance) {
            return lodLevels[i].level;
        }
    }
    return 0;
}

/**
 * @brief 获取指定 LOD 层级的触发距离
 * @param lod LOD 层级
 * @return 触发距离
 */
float LODSystem::getLODDistance(int lod) const {
    for (const auto& level : lodLevels) {
        if (level.level == lod) {
            return level.distance;
        }
    }
    return 0.0f;
}

/**
 * @brief 获取指定 LOD 层级的分辨率比例
 * @param lod LOD 层级
 * @return 分辨率比例
 */
float LODSystem::getLODResolution(int lod) const {
    for (const auto& level : lodLevels) {
        if (level.level == lod) {
            return level.resolution;
        }
    }
    return 1.0f;
}

/**
 * @brief 更新区块的 LOD 数据
 * @param chunkPos 区块位置
 * @param section 区块数据
 * @param cameraPos 相机位置
 */
void LODSystem::updateChunkLOD(const glm::ivec2& chunkPos, const ChunkSection& section, const glm::vec3& cameraPos) {
    ChunkLODData& lodData = chunkLODMap[chunkPos];
    
    // 计算相机到区块的距离
    glm::vec3 chunkCenter(chunkPos.x * 16 + 8, 64, chunkPos.y * 16 + 8);
    float distance = glm::distance(cameraPos, chunkCenter);
    
    // 确定需要的 LOD 层级
    int targetLOD = getLODForDistance(distance);
    
    // 确保 LOD 数据存在
    if (lodData.meshes.size() <= targetLOD) {
        lodData.meshes.resize(targetLOD + 1);
    }
    
    // 如果需要更新
    if (lodData.needsUpdate || lodData.meshes[targetLOD].vertices.empty()) {
        // 生成对应 LOD 的网格
        ChunkMeshBuilder builder;
        float resolution = getLODResolution(targetLOD);
        
        // 简化实现，实际需要根据 resolution 进行几何简化
        lodData.meshes[targetLOD] = builder.buildMesh(section);
        lodData.needsUpdate = false;
    }
}

/**
 * @brief 获取区块的 LOD 网格
 * @param chunkPos 区块位置
 * @param lod LOD 层级
 * @return 网格数据
 */
const MeshData& LODSystem::getChunkMesh(const glm::ivec2& chunkPos, int lod) const {
    auto it = chunkLODMap.find(chunkPos);
    if (it != chunkLODMap.end()) {
        const ChunkLODData& lodData = it->second;
        if (lod < lodData.meshes.size()) {
            return lodData.meshes[lod];
        }
    }
    
    // 返回空网格
    static MeshData emptyMesh;
    return emptyMesh;
}

/**
 * @brief 获取最大 LOD 层级
 * @return 最大 LOD 层级
 */
int LODSystem::getMaxLOD() const {
    return maxLOD;
}

/**
 * @brief 获取所有 LOD 层级
 * @return LOD 层级列表
 */
const std::vector<LODSystem::LODLevel>& LODSystem::getLODLevels() const {
    return lodLevels;
}

/**
 * @brief 清除指定区块的 LOD 数据
 * @param chunkPos 区块位置
 */
void LODSystem::clearChunkLOD(const glm::ivec2& chunkPos) {
    chunkLODMap.erase(chunkPos);
}

/**
 * @brief 清除所有区块的 LOD 数据
 */
void LODSystem::clearAllChunkLOD() {
    chunkLODMap.clear();
}

} // namespace renderer
} // namespace nve