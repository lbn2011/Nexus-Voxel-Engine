#include "world/StarLightEngine.hpp"
#include "core/LogManager.hpp"

namespace nve {
namespace world {

/**
 * @brief StarLightEngine 构造函数
 * @param skylightPropagator 是否为天空光照传播器
 */
StarLightEngine::StarLightEngine(bool skylightPropagator) 
    : skylightPropagator(skylightPropagator),
      emittedLightMask(skylightPropagator ? 0 : 0xF) {
    clearCache();
}

/**
 * @brief 清空缓存
 */
void StarLightEngine::clearCache() {
    for (int i = 0; i < 3 * 3 * 16; ++i) {
        sectionCache[i] = nullptr;
        nibbleCache[i] = nullptr;
        notifyUpdateCache[i] = false;
    }
}

/**
 * @brief 获取区块
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @return 区块指针
 */
ChunkSection* StarLightEngine::getSection(int x, int y, int z) {
    // 简化实现，实际需要根据世界坐标获取区块
    return nullptr;
}

/**
 * @brief 获取光照数据
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @return 光照数据指针
 */
SWMRNibbleArray* StarLightEngine::getNibbleArray(int x, int y, int z) {
    // 简化实现，实际需要获取对应位置的光照数据
    return nullptr;
}

/**
 * @brief 获取光照等级
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @return 光照等级
 */
int StarLightEngine::getLightLevel(int x, int y, int z) {
    // 简化实现，实际需要从 SWMRNibbleArray 中获取
    return 0;
}

/**
 * @brief 设置光照等级
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @param level 光照等级
 */
void StarLightEngine::setLightLevel(int x, int y, int z, int level) {
    // 简化实现，实际需要设置到 SWMRNibbleArray 中
}

/**
 * @brief 获取相反方向
 * @param dir 方向
 * @return 相反方向
 */
AxisDirection StarLightEngine::getOppositeDirection(AxisDirection dir) {
    return OPPOSITE_DIRECTIONS[static_cast<int>(dir)];
}

/**
 * @brief 获取方向偏移
 * @param dir 方向
 * @return 方向偏移
 */
glm::ivec3 StarLightEngine::getDirectionOffset(AxisDirection dir) {
    return DIRECTION_OFFSETS[static_cast<int>(dir)];
}

/**
 * @brief 获取除了当前方向之外的所有方向
 * @param dir 方向
 * @return 方向掩码
 */
u64 StarLightEngine::getEverythingButThisDirection(AxisDirection dir) {
    return EVERYTHING_BUT_THIS_DIRECTION[static_cast<int>(dir)];
}

/**
 * @brief 获取除了相反方向之外的所有方向
 * @param dir 方向
 * @return 方向掩码
 */
u64 StarLightEngine::getEverythingButTheOppositeDirection(AxisDirection dir) {
    return EVERYTHING_BUT_THE_OPPOSITE_DIRECTION[static_cast<int>(dir)];
}

/**
 * @brief BlockStarLightEngine 构造函数
 */
BlockStarLightEngine::BlockStarLightEngine() : StarLightEngine(false) {
}

/**
 * @brief 传播方块光照
 * @param section 区块
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @param level 光照等级
 */
void BlockStarLightEngine::propagateLight(ChunkSection& section, int x, int y, int z, int level) {
    // 基于 BFS 的光照传播算法
    struct LightNode {
        int x, y, z;
        int level;
    };
    
    std::queue<LightNode> queue;
    queue.push({x, y, z, level});
    
    while (!queue.empty()) {
        LightNode node = queue.front();
        queue.pop();
        
        if (node.level <= 0) continue;
        
        // 检查当前位置是否可以传播光照
        u8 blockId = section.getBlockId(node.x, node.y, node.z);
        if (blockId == 0) { // 空气方块
            setLightLevel(node.x, node.y, node.z, node.level);
            
            // 向六个方向传播
            for (int i = 0; i < 6; ++i) {
                AxisDirection dir = static_cast<AxisDirection>(i);
                glm::ivec3 offset = getDirectionOffset(dir);
                
                int nx = node.x + offset.x;
                int ny = node.y + offset.y;
                int nz = node.z + offset.z;
                
                if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                    int currentLevel = getLightLevel(nx, ny, nz);
                    if (currentLevel < node.level - 1) {
                        queue.push({nx, ny, nz, node.level - 1});
                    }
                }
            }
        }
    }
}

/**
 * @brief 更新区块光照
 * @param section 区块
 */
void BlockStarLightEngine::updateLight(ChunkSection& section) {
    // 简化实现，实际需要处理整个区块的光照更新
}

/**
 * @brief SkyStarLightEngine 构造函数
 */
SkyStarLightEngine::SkyStarLightEngine() : StarLightEngine(true) {
}

/**
 * @brief 传播天空光照
 * @param section 区块
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @param level 光照等级
 */
void SkyStarLightEngine::propagateLight(ChunkSection& section, int x, int y, int z, int level) {
    // 基于 BFS 的天空光照传播算法
    struct LightNode {
        int x, y, z;
        int level;
    };
    
    std::queue<LightNode> queue;
    queue.push({x, y, z, level});
    
    while (!queue.empty()) {
        LightNode node = queue.front();
        queue.pop();
        
        if (node.level <= 0) continue;
        
        // 检查当前位置是否可以传播光照
        u8 blockId = section.getBlockId(node.x, node.y, node.z);
        if (blockId == 0) { // 空气方块
            setLightLevel(node.x, node.y, node.z, node.level);
            
            // 向六个方向传播，优先向下
            for (int i = 0; i < 6; ++i) {
                AxisDirection dir = static_cast<AxisDirection>(i);
                glm::ivec3 offset = getDirectionOffset(dir);
                
                int nx = node.x + offset.x;
                int ny = node.y + offset.y;
                int nz = node.z + offset.z;
                
                if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                    int currentLevel = getLightLevel(nx, ny, nz);
                    if (currentLevel < node.level) {
                        queue.push({nx, ny, nz, node.level});
                    }
                }
            }
        }
    }
}

/**
 * @brief 更新区块天空光照
 * @param section 区块
 */
void SkyStarLightEngine::updateLight(ChunkSection& section) {
    // 简化实现，实际需要处理整个区块的天空光照更新
    // 从顶部开始向下传播光照
    for (int x = 0; x < 16; ++x) {
        for (int z = 0; z < 16; ++z) {
            propagateLight(section, x, 15, z, MAX_LIGHT_LEVEL);
        }
    }
}

} // namespace world
} // namespace nve