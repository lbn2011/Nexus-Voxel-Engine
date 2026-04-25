#include "renderer/LODSystem.hpp"
#include "core/LogManager.hpp"
#include <algorithm>
#include <set>
#include <tuple>

namespace nve {

namespace renderer {

/**
 * @brief LOD 系统构造函数
 * @param maxLOD 最大 LOD 层级
 */
LODSystem::LODSystem(int maxLOD) : maxLOD(maxLOD) {
    // 默认 LOD 层级
    addLODLevel(0, 0.0f, 1.0f);      // 最高细节
    addLODLevel(1, 24.0f, 0.5f);     // 中等细节
    addLODLevel(2, 48.0f, 0.25f);    // 低细节
    addLODLevel(3, 96.0f, 0.125f);   // 最低细节
    
    NVE_CORE_INFO("LODSystem initialized with max LOD {}", maxLOD);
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
    for (int i = static_cast<int>(lodLevels.size()) - 1; i >= 0; --i) {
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
 * @brief 合并相邻的相同方块以减少面数
 * @param builder 网格构建器
 * @param section 区块数据
 * @param resolution 分辨率（1 = 无合并，2 = 2x2 合并等）
 */
static void buildLODMesh(ChunkMesh& mesh, const world::ChunkSection& section, int resolution) {
    ChunkMeshBuilder builder;
    
    if (resolution <= 1) {
        // LOD 0：完整网格
        mesh = builder.buildMesh(section);
        return;
    }
    
    // 对于 LOD > 0，我们执行贪婪网格和合并
    // 步骤1：构建 16/resolution x 16/resolution x 16/resolution 的简化网格
    int step = std::max(1, resolution);
    // int size = 16 / step; // 预留，暂未使用
    
    // 使用 set 跟踪已经处理过的区域
    std::set<std::tuple<int, int, int>> processed;
    
    for (int x = 0; x < 16; x += step) {
        for (int y = 0; y < 16; y += step) {
            for (int z = 0; z < 16; z += step) {
                // 检查这个区域是否已处理
                auto key = std::make_tuple(x, y, z);
                if (processed.count(key)) {
                    continue;
                }
                
                // 获取当前方块的ID
                u8 blockId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(y), static_cast<u8>(z));
                
                // 如果是空气，跳过
                if (blockId == 0) {
                    continue;
                }
                
                // 尝试贪婪合并
                int maxWidth = 1;
                int maxHeight = 1;
                int maxDepth = 1;
                
                // 扩展宽度
                for (int w = step; x + w < 16; w += step) {
                    bool canExpand = true;
                    for (int dy = 0; dy < maxHeight * step; dy += step) {
                        for (int dz = 0; dz < maxDepth * step; dz += step) {
                            u8 checkId = section.getBlockId(
                                static_cast<u8>(x + w),
                                static_cast<u8>(y + dy),
                                static_cast<u8>(z + dz)
                            );
                            if (checkId != blockId) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (!canExpand) break;
                    }
                    if (!canExpand) break;
                    maxWidth++;
                }
                
                // 扩展高度
                for (int h = step; y + h < 16; h += step) {
                    bool canExpand = true;
                    for (int dx = 0; dx < maxWidth * step; dx += step) {
                        for (int dz = 0; dz < maxDepth * step; dz += step) {
                            u8 checkId = section.getBlockId(
                                static_cast<u8>(x + dx),
                                static_cast<u8>(y + h),
                                static_cast<u8>(z + dz)
                            );
                            if (checkId != blockId) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (!canExpand) break;
                    }
                    if (!canExpand) break;
                    maxHeight++;
                }
                
                // 扩展深度
                for (int d = step; z + d < 16; d += step) {
                    bool canExpand = true;
                    for (int dx = 0; dx < maxWidth * step; dx += step) {
                        for (int dy = 0; dy < maxHeight * step; dy += step) {
                            u8 checkId = section.getBlockId(
                                static_cast<u8>(x + dx),
                                static_cast<u8>(y + dy),
                                static_cast<u8>(z + d)
                            );
                            if (checkId != blockId) {
                                canExpand = false;
                                break;
                            }
                        }
                        if (!canExpand) break;
                    }
                    if (!canExpand) break;
                    maxDepth++;
                }
                
                // 标记已处理区域
                for (int dx = 0; dx < maxWidth * step; dx += step) {
                    for (int dy = 0; dy < maxHeight * step; dy += step) {
                        for (int dz = 0; dz < maxDepth * step; dz += step) {
                            processed.insert(std::make_tuple(x + dx, y + dy, z + dz));
                        }
                    }
                }
                
                // 真正构建简化的几何体
                int actualWidth = maxWidth * step;
                int actualHeight = maxHeight * step;
                int actualDepth = maxDepth * step;
                
                // 添加简化的顶点 - 只渲染合并后的大盒子的外部面
                glm::vec3 basePos(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
                glm::vec3 size(static_cast<float>(actualWidth), static_cast<float>(actualHeight), static_cast<float>(actualDepth));
                
                // 顶点顺序：每个面 4 个顶点
                std::vector<glm::vec3> facePositions = {
                    // 前面 (z+)
                    basePos + glm::vec3(0, 0, size.z),
                    basePos + glm::vec3(size.x, 0, size.z),
                    basePos + glm::vec3(size.x, size.y, size.z),
                    basePos + glm::vec3(0, size.y, size.z),
                    // 后面 (z-)
                    basePos + glm::vec3(size.x, 0, 0),
                    basePos + glm::vec3(0, 0, 0),
                    basePos + glm::vec3(0, size.y, 0),
                    basePos + glm::vec3(size.x, size.y, 0),
                    // 右面 (x+)
                    basePos + glm::vec3(size.x, 0, size.z),
                    basePos + glm::vec3(size.x, 0, 0),
                    basePos + glm::vec3(size.x, size.y, 0),
                    basePos + glm::vec3(size.x, size.y, size.z),
                    // 左面 (x-)
                    basePos + glm::vec3(0, 0, 0),
                    basePos + glm::vec3(0, 0, size.z),
                    basePos + glm::vec3(0, size.y, size.z),
                    basePos + glm::vec3(0, size.y, 0),
                    // 上面 (y+)
                    basePos + glm::vec3(0, size.y, size.z),
                    basePos + glm::vec3(size.x, size.y, size.z),
                    basePos + glm::vec3(size.x, size.y, 0),
                    basePos + glm::vec3(0, size.y, 0),
                    // 下面 (y-)
                    basePos + glm::vec3(0, 0, 0),
                    basePos + glm::vec3(size.x, 0, 0),
                    basePos + glm::vec3(size.x, 0, size.z),
                    basePos + glm::vec3(0, 0, size.z)
                };
                
                // 法向量
                std::vector<glm::vec3> faceNormals = {
                    glm::vec3(0, 0, 1), glm::vec3(0, 0, 1), glm::vec3(0, 0, 1), glm::vec3(0, 0, 1),
                    glm::vec3(0, 0, -1), glm::vec3(0, 0, -1), glm::vec3(0, 0, -1), glm::vec3(0, 0, -1),
                    glm::vec3(1, 0, 0), glm::vec3(1, 0, 0), glm::vec3(1, 0, 0), glm::vec3(1, 0, 0),
                    glm::vec3(-1, 0, 0), glm::vec3(-1, 0, 0), glm::vec3(-1, 0, 0), glm::vec3(-1, 0, 0),
                    glm::vec3(0, 1, 0), glm::vec3(0, 1, 0), glm::vec3(0, 1, 0), glm::vec3(0, 1, 0),
                    glm::vec3(0, -1, 0), glm::vec3(0, -1, 0), glm::vec3(0, -1, 0), glm::vec3(0, -1, 0)
                };
                
                // 纹理坐标
                std::vector<glm::vec2> faceUVs = {
                    glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1),
                    glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1),
                    glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1),
                    glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1),
                    glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1),
                    glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1)
                };
                
                // 检查每个面是否可见（相邻方块是否不透明）
                std::vector<bool> faceVisible(6, true);
                
                // 前面 (z+)
                if (z + actualDepth < 16) {
                    u8 neighborId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(y), static_cast<u8>(z + actualDepth));
                    if (neighborId != 0) faceVisible[0] = false;
                }
                // 后面 (z-)
                if (z > 0) {
                    u8 neighborId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(y), static_cast<u8>(z - 1));
                    if (neighborId != 0) faceVisible[1] = false;
                }
                // 右面 (x+)
                if (x + actualWidth < 16) {
                    u8 neighborId = section.getBlockId(static_cast<u8>(x + actualWidth), static_cast<u8>(y), static_cast<u8>(z));
                    if (neighborId != 0) faceVisible[2] = false;
                }
                // 左面 (x-)
                if (x > 0) {
                    u8 neighborId = section.getBlockId(static_cast<u8>(x - 1), static_cast<u8>(y), static_cast<u8>(z));
                    if (neighborId != 0) faceVisible[3] = false;
                }
                // 上面 (y+)
                if (y + actualHeight < 16) {
                    u8 neighborId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(y + actualHeight), static_cast<u8>(z));
                    if (neighborId != 0) faceVisible[4] = false;
                }
                // 下面 (y-)
                if (y > 0) {
                    u8 neighborId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(y - 1), static_cast<u8>(z));
                    if (neighborId != 0) faceVisible[5] = false;
                }
                
                // 保存当前顶点数量
                u32 baseVertex = static_cast<u32>(mesh.vertices.size());
                
                // 添加可见的面
                for (int face = 0; face < 6; ++face) {
                    if (!faceVisible[face]) continue;
                    
                    // 添加 4 个顶点
                    for (int v = 0; v < 4; ++v) {
                        BlockVertex vertex;
                        vertex.position = facePositions[face * 4 + v];
                        vertex.normal = faceNormals[face * 4 + v];
                        vertex.uv = faceUVs[face * 4 + v];
                        vertex.color = glm::vec3(1.0f);
                        mesh.vertices.push_back(vertex);
                    }
                    
                    // 添加 6 个索引（两个三角形）
                    mesh.indices.push_back(baseVertex + face * 4 + 0);
                    mesh.indices.push_back(baseVertex + face * 4 + 1);
                    mesh.indices.push_back(baseVertex + face * 4 + 2);
                    mesh.indices.push_back(baseVertex + face * 4 + 0);
                    mesh.indices.push_back(baseVertex + face * 4 + 2);
                    mesh.indices.push_back(baseVertex + face * 4 + 3);
                }
            }
        }
    }
    
    // 如果没有生成任何顶点，使用原始网格
    if (mesh.vertices.empty()) {
        mesh = builder.buildMesh(section);
    }
    
    mesh.isEmpty = mesh.vertices.empty();
}

/**
 * @brief 更新区块的 LOD 数据（完整实现）
 * @param chunkPos 区块位置
 * @param section 区块数据
 * @param cameraPos 相机位置
 */
void LODSystem::updateChunkLOD(const glm::ivec2& chunkPos, const world::ChunkSection& section, const glm::vec3& cameraPos) {
    ChunkLODData& lodData = chunkLODMap[chunkPos];
    
    // 计算相机到区块的距离
    glm::vec3 chunkCenter(chunkPos.x * 16 + 8, 64, chunkPos.y * 16 + 8);
    float distance = glm::distance(cameraPos, chunkCenter);
    
    // 确定需要的 LOD 层级
    int targetLOD = getLODForDistance(distance);
    targetLOD = std::min(targetLOD, maxLOD);
    
    // 确保 LOD 数据存在
    if (lodData.meshes.size() <= targetLOD) {
        lodData.meshes.resize(targetLOD + 1);
    }
    
    // 如果需要更新
    if (lodData.needsUpdate || lodData.meshes[targetLOD].vertices.empty()) {
        // 生成对应 LOD 的网格
        float resolution = getLODResolution(targetLOD);
        int step = static_cast<int>(1.0f / resolution);
        step = std::max(1, std::min(8, step));
        
        NVE_CORE_DEBUG("Building LOD {} mesh for chunk ({}, {}) with step {}", 
            targetLOD, chunkPos.x, chunkPos.y, step);
        
        // 构建简化网格
        buildLODMesh(lodData.meshes[targetLOD], section, step);
        lodData.needsUpdate = false;
    }
}

/**
 * @brief 获取区块的 LOD 网格
 * @param chunkPos 区块位置
 * @param lod LOD 层级
 * @return 网格数据
 */
const ChunkMesh& LODSystem::getChunkMesh(const glm::ivec2& chunkPos, int lod) const {
    auto it = chunkLODMap.find(chunkPos);
    if (it != chunkLODMap.end()) {
        const ChunkLODData& lodData = it->second;
        int safeLOD = std::min(lod, static_cast<int>(lodData.meshes.size()) - 1);
        if (safeLOD >= 0) {
            return lodData.meshes[safeLOD];
        }
    }
    
    // 返回空网格
    static ChunkMesh emptyMesh;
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