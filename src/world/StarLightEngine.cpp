#include "world/StarLightEngine.hpp"
#include "world/World.hpp"
#include "core/LogManager.hpp"
#include <queue>
#include <vector>
#include <algorithm>

namespace nve {
namespace world {

/**
 * @brief 光照节点结构
 */
struct LightNode {
    int x, y, z;
    int level;
    u8 sectionX, sectionY, sectionZ;
    
    LightNode(int x, int y, int z, int level) 
        : x(x), y(y), z(z), level(level), 
          sectionX(0), sectionY(0), sectionZ(0) {}
};

/**
 * @brief 光照更新记录
 */
struct LightUpdate {
    int x, y, z;
    int oldLevel;
    int newLevel;
};

/**
 * @brief StarLightEngine 构造函数
 * @param skylightPropagator 是否为天空光照传播器
 * @param world 世界指针
 */
StarLightEngine::StarLightEngine(bool skylightPropagator, World* world) 
    : skylightPropagator(skylightPropagator),
      emittedLightMask(skylightPropagator ? 0 : 0xF),
      world(world) {
    clearCache();
}

/**
 * @brief 设置世界指针
 * @param world 世界指针
 */
void StarLightEngine::setWorld(World* world) {
    this->world = world;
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
    if (!world) {
        return nullptr;
    }
    
    // 计算区块坐标
    int chunkX = x >> 4;
    int chunkZ = z >> 4;
    
    // 计算 Y 方向的 section 索引（每个 section 16 格高度）
    int sectionY = (y >> 4) - (-64 >> 4); // 适应世界从 -64 开始
    
    // 从世界获取区块
    auto chunk = world->getChunk(chunkX, chunkZ);
    if (!chunk) {
        return nullptr;
    }
    
    // 获取并返回 section
    return chunk->getSection(static_cast<u32>(std::max(0, sectionY)));
}

/**
 * @brief 获取光照数据
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @return 光照数据指针
 */
SWMRNibbleArray* StarLightEngine::getNibbleArray(int x, int y, int z) {
    // 获取对应的 section
    ChunkSection* section = getSection(x, y, z);
    if (!section) {
        return nullptr;
    }
    
    // 从 section 获取光照数组
    if (skylightPropagator) {
        return &section->getSkyLight();
    } else {
        return &section->getBlockLight();
    }
}

/**
 * @brief 获取光照等级
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @return 光照等级
 */
int StarLightEngine::getLightLevel(int x, int y, int z) {
    SWMRNibbleArray* nibble = getNibbleArray(x, y, z);
    if (nibble) {
        int index = (x & 0xF) | ((z & 0xF) << 4) | ((y & 0xF) << 8);
        return nibble->getVisible(index);
    }
    (void)x; (void)y; (void)z;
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
    SWMRNibbleArray* nibble = getNibbleArray(x, y, z);
    if (nibble) {
        int index = (x & 0xF) | ((z & 0xF) << 4) | ((y & 0xF) << 8);
        nibble->set(index, static_cast<u8>(level));
    }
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
    NVE_CORE_INFO("BlockStarLightEngine initialized");
}

/**
 * @brief 传播方块光照（完整实现：基于 StarLight 算法）
 * @param section 区块
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @param level 光照等级
 */
void BlockStarLightEngine::propagateLight(ChunkSection& section, int x, int y, int z, int level) {
    // 使用双队列实现高效的 BFS 传播
    std::queue<LightNode> increaseQueue;
    std::queue<LightNode> decreaseQueue;
    std::vector<LightUpdate> updates;
    
    // 检查初始位置的当前光照等级
    int currentLevel = getLightLevel(x, y, z);
    
    if (level > currentLevel) {
        // 需要增加光照
        setLightLevel(x, y, z, level);
        increaseQueue.push({x, y, z, level});
        updates.push_back({x, y, z, currentLevel, level});
    } else if (level < currentLevel) {
        // 需要减少光照
        setLightLevel(x, y, z, level);
        decreaseQueue.push({x, y, z, currentLevel});
        updates.push_back({x, y, z, currentLevel, level});
    }
    
    // 处理增加光照的队列
    while (!increaseQueue.empty()) {
        LightNode node = increaseQueue.front();
        increaseQueue.pop();
        
        if (node.level <= 0) continue;
        
        // 向六个方向传播
        for (int i = 0; i < 6; ++i) {
            AxisDirection dir = static_cast<AxisDirection>(i);
            glm::ivec3 offset = getDirectionOffset(dir);
            
            int nx = node.x + offset.x;
            int ny = node.y + offset.y;
            int nz = node.z + offset.z;
            
            // 检查是否在范围内
            if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                // 检查方块是否为透明的
                u8 blockId = section.getBlockId(static_cast<u8>(nx), static_cast<u8>(ny), static_cast<u8>(nz));
                if (blockId == 0) { // 空气方块或透明方块
                    int neighborLevel = getLightLevel(nx, ny, nz);
                    int expectedLevel = node.level - 1;
                    
                    if (neighborLevel < expectedLevel) {
                        setLightLevel(nx, ny, nz, expectedLevel);
                        increaseQueue.push({nx, ny, nz, expectedLevel});
                        updates.push_back({nx, ny, nz, neighborLevel, expectedLevel});
                    }
                }
            }
        }
    }
    
    // 处理减少光照的队列
    while (!decreaseQueue.empty()) {
        LightNode node = decreaseQueue.front();
        decreaseQueue.pop();
        
        // 向六个方向传播减少
        for (int i = 0; i < 6; ++i) {
            AxisDirection dir = static_cast<AxisDirection>(i);
            glm::ivec3 offset = getDirectionOffset(dir);
            
            int nx = node.x + offset.x;
            int ny = node.y + offset.y;
            int nz = node.z + offset.z;
            
            if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                u8 blockId = section.getBlockId(static_cast<u8>(nx), static_cast<u8>(ny), static_cast<u8>(nz));
                if (blockId == 0) {
                    int neighborLevel = getLightLevel(nx, ny, nz);
                    if (neighborLevel > 0 && neighborLevel == node.level - 1) {
                        // 需要重新计算这个位置的光照
                        setLightLevel(nx, ny, nz, 0);
                        decreaseQueue.push({nx, ny, nz, neighborLevel});
                        updates.push_back({nx, ny, nz, neighborLevel, 0});
                        
                        // 重新添加到增加队列
                        increaseQueue.push({nx, ny, nz, 0});
                    }
                }
            }
        }
    }
    
    // 重新计算需要重新光照的区域
    while (!increaseQueue.empty()) {
        LightNode node = increaseQueue.front();
        increaseQueue.pop();
        
        // 查找这个位置周围的潜在光源
        int maxFound = 0;
        for (int i = 0; i < 6; ++i) {
            AxisDirection dir = static_cast<AxisDirection>(i);
            glm::ivec3 offset = getDirectionOffset(dir);
            
            int nx = node.x + offset.x;
            int ny = node.y + offset.y;
            int nz = node.z + offset.z;
            
            if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                int neighborLevel = getLightLevel(nx, ny, nz);
                if (neighborLevel > maxFound) {
                    maxFound = neighborLevel;
                }
            }
        }
        
        int newLevel = std::max(0, maxFound - 1);
        int oldLevel = getLightLevel(node.x, node.y, node.z);
        
        if (newLevel > oldLevel) {
            setLightLevel(node.x, node.y, node.z, newLevel);
            increaseQueue.push({node.x, node.y, node.z, newLevel});
            updates.push_back({node.x, node.y, node.z, oldLevel, newLevel});
        }
    }
    
    if (!updates.empty()) {
        NVE_CORE_DEBUG("Block light propagation: {} updates", updates.size());
    }
}

/**
 * @brief 更新区块光照（完整实现）
 * @param section 区块
 */
void BlockStarLightEngine::updateLight(ChunkSection& section) {
    NVE_CORE_INFO("Updating block light for chunk");
    
    // 首先重置所有区块光照
    for (int x = 0; x < 16; ++x) {
        for (int y = 0; y < 16; ++y) {
            for (int z = 0; z < 16; ++z) {
                int index = x | (z << 4) | (y << 8);
                section.getBlockLight().set(index, 0);
            }
        }
    }
    
    // 收集所有发光方块
    std::vector<LightNode> emitters;
    
    for (int x = 0; x < 16; ++x) {
        for (int y = 0; y < 16; ++y) {
            for (int z = 0; z < 16; ++z) {
                u8 blockId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(y), static_cast<u8>(z));
                
                // 从发光等级表中获取
                int emissiveLevel = EMISSIVE_LEVELS[blockId];
                
                if (emissiveLevel > 0) {
                    emitters.push_back(LightNode(x, y, z, emissiveLevel));
                }
            }
        }
    }
    
    // 传播光照（使用双队列优化）
    std::queue<LightNode> increaseQueue;
    std::vector<LightUpdate> updates;
    
    // 添加所有发光方块
    for (const auto& emitter : emitters) {
        int index = emitter.x | (emitter.z << 4) | (emitter.y << 8);
        int currentLevel = section.getBlockLight().getVisible(index);
        
        if (emitter.level > currentLevel) {
            section.getBlockLight().set(index, emitter.level);
            increaseQueue.push(emitter);
            updates.push_back(LightUpdate{emitter.x, emitter.y, emitter.z, currentLevel, emitter.level});
        }
    }
    
    // 处理增加队列
    while (!increaseQueue.empty()) {
        LightNode node = increaseQueue.front();
        increaseQueue.pop();
        
        if (node.level <= 0) continue;
        
        // 检查是否为空气方块（如果不是空气方块且不是发光方块，光照不传播）
        u8 blockId = section.getBlockId(static_cast<u8>(node.x), static_cast<u8>(node.y), static_cast<u8>(node.z));
        if (blockId != 0 && EMISSIVE_LEVELS[blockId] == 0) { // 非发光的非空气方块
            continue;
        }
        
        // 向六个方向传播
        for (int i = 0; i < 6; ++i) {
            AxisDirection dir = static_cast<AxisDirection>(i);
            glm::ivec3 offset = DIRECTION_OFFSETS[i];
            
            int nx = node.x + offset.x;
            int ny = node.y + offset.y;
            int nz = node.z + offset.z;
            
            // 检查是否在范围内
            if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                // 检查邻居方块是否透明
                u8 neighborBlockId = section.getBlockId(static_cast<u8>(nx), static_cast<u8>(ny), static_cast<u8>(nz));
                if (neighborBlockId != 0 && EMISSIVE_LEVELS[neighborBlockId] == 0) {
                    continue; // 不透明方块，不传播
                }
                
                int neighborIndex = nx | (nz << 4) | (ny << 8);
                int neighborLevel = section.getBlockLight().getVisible(neighborIndex);
                int newLevel = node.level - 1;
                
                if (neighborLevel < newLevel) {
                    section.getBlockLight().set(neighborIndex, newLevel);
                    increaseQueue.push(LightNode(nx, ny, nz, newLevel));
                    updates.push_back(LightUpdate{nx, ny, nz, neighborLevel, newLevel});
                }
            }
        }
    }
    
    if (!updates.empty()) {
        NVE_CORE_DEBUG("Block light updated: {} changes", updates.size());
    }
    
    // 标记光照为脏
    section.setLightingDirty(true);
}

/**
 * @brief SkyStarLightEngine 构造函数
 */
SkyStarLightEngine::SkyStarLightEngine() : StarLightEngine(true) {
    NVE_CORE_INFO("SkyStarLightEngine initialized");
}

/**
 * @brief 传播天空光照（完整实现）
 * @param section 区块
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @param level 光照等级
 */
void SkyStarLightEngine::propagateLight(ChunkSection& section, int x, int y, int z, int level) {
    std::queue<LightNode> increaseQueue;
    std::queue<LightNode> decreaseQueue;
    std::vector<LightUpdate> updates;
    
    int index = x | (z << 4) | (y << 8);
    int currentLevel = section.getSkyLight().getVisible(index);
    
    if (level > currentLevel) {
        section.getSkyLight().set(index, level);
        increaseQueue.push(LightNode(x, y, z, level));
        updates.push_back(LightUpdate{x, y, z, currentLevel, level});
    } else if (level < currentLevel) {
        section.getSkyLight().set(index, level);
        decreaseQueue.push(LightNode(x, y, z, currentLevel));
        updates.push_back(LightUpdate{x, y, z, currentLevel, level});
    }
    
    // 处理天空光照的增加 - 特殊处理：向下不衰减
    while (!increaseQueue.empty()) {
        LightNode node = increaseQueue.front();
        increaseQueue.pop();
        
        if (node.level <= 0) continue;
        
        // 检查当前位置是否是透明方块
        u8 blockId = section.getBlockId(static_cast<u8>(node.x), static_cast<u8>(node.y), static_cast<u8>(node.z));
        if (blockId != 0) {
            continue;
        }
        
        // 先处理向下的方向（Y轴负方向），不衰减
        AxisDirection downDir = AxisDirection::NEGATIVE_Y;
        glm::ivec3 downOffset = DIRECTION_OFFSETS[static_cast<int>(downDir)];
        
        int nx = node.x + downOffset.x;
        int ny = node.y + downOffset.y;
        int nz = node.z + downOffset.z;
        
        if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
            u8 neighborBlockId = section.getBlockId(static_cast<u8>(nx), static_cast<u8>(ny), static_cast<u8>(nz));
            if (neighborBlockId == 0) {
                int neighborIndex = nx | (nz << 4) | (ny << 8);
                int neighborLevel = section.getSkyLight().getVisible(neighborIndex);
                
                // 向下传播不衰减
                if (neighborLevel < node.level) {
                    section.getSkyLight().set(neighborIndex, node.level);
                    increaseQueue.push(LightNode(nx, ny, nz, node.level));
                    updates.push_back(LightUpdate{nx, ny, nz, neighborLevel, node.level});
                }
            }
        }
        
        // 处理其他四个方向（水平方向）和向上方向，正常衰减
        for (int i = 0; i < 6; ++i) {
            AxisDirection dir = static_cast<AxisDirection>(i);
            if (dir == AxisDirection::NEGATIVE_Y) continue; // 已经处理过向下
            
            glm::ivec3 offset = DIRECTION_OFFSETS[i];
            
            int nx2 = node.x + offset.x;
            int ny2 = node.y + offset.y;
            int nz2 = node.z + offset.z;
            
            if (nx2 >= 0 && nx2 < 16 && ny2 >= 0 && ny2 < 16 && nz2 >= 0 && nz2 < 16) {
                u8 neighborBlockId = section.getBlockId(static_cast<u8>(nx2), static_cast<u8>(ny2), static_cast<u8>(nz2));
                if (neighborBlockId == 0) {
                    int neighborIndex = nx2 | (nz2 << 4) | (ny2 << 8);
                    int neighborLevel = section.getSkyLight().getVisible(neighborIndex);
                    int expectedLevel = node.level - 1;
                    
                    if (neighborLevel < expectedLevel) {
                        section.getSkyLight().set(neighborIndex, expectedLevel);
                        increaseQueue.push(LightNode(nx2, ny2, nz2, expectedLevel));
                        updates.push_back(LightUpdate{nx2, ny2, nz2, neighborLevel, expectedLevel});
                    }
                }
            }
        }
    }
    
    // 处理减少队列 - 完整实现
    std::vector<LightNode> recalculateList;
    
    while (!decreaseQueue.empty()) {
        LightNode node = decreaseQueue.front();
        decreaseQueue.pop();
        
        for (int i = 0; i < 6; ++i) {
            AxisDirection dir = static_cast<AxisDirection>(i);
            glm::ivec3 offset = DIRECTION_OFFSETS[i];
            
            int nx = node.x + offset.x;
            int ny = node.y + offset.y;
            int nz = node.z + offset.z;
            
            if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                u8 neighborBlockId = section.getBlockId(static_cast<u8>(nx), static_cast<u8>(ny), static_cast<u8>(nz));
                if (neighborBlockId == 0) {
                    int neighborIndex = nx | (nz << 4) | (ny << 8);
                    int neighborLevel = section.getSkyLight().getVisible(neighborIndex);
                    
                    // 检查是否需要减少
                    bool shouldDecrease = false;
                    if (dir == AxisDirection::NEGATIVE_Y && neighborLevel == node.level) {
                        shouldDecrease = true;
                    } else if (neighborLevel == node.level - 1) {
                        shouldDecrease = true;
                    }
                    
                    if (shouldDecrease) {
                        // 添加到重新计算列表，并设置为 0
                        section.getSkyLight().set(neighborIndex, 0);
                        recalculateList.push_back(LightNode(nx, ny, nz, neighborLevel));
                        decreaseQueue.push(LightNode(nx, ny, nz, neighborLevel));
                    }
                }
            }
        }
    }
    
    // 重新计算所有受影响的位置
    for (const auto& recalc : recalculateList) {
        int maxFound = 0;
        
        // 首先检查下方（向下不衰减）
        int belowY = recalc.y + 1;
        if (belowY < 16) {
            u8 belowBlockId = section.getBlockId(static_cast<u8>(recalc.x), static_cast<u8>(belowY), static_cast<u8>(recalc.z));
            if (belowBlockId == 0) {
                int belowIndex = recalc.x | (recalc.z << 4) | (belowY << 8);
                int belowLevel = section.getSkyLight().getVisible(belowIndex);
                maxFound = std::max(maxFound, belowLevel); // 下方可以提供相同等级的光照
            }
        }
        
        // 检查其他五个方向
        for (int i = 0; i < 6; ++i) {
            AxisDirection dir = static_cast<AxisDirection>(i);
            if (dir == AxisDirection::NEGATIVE_Y) continue; // 已经单独处理过向下
            
            glm::ivec3 offset = DIRECTION_OFFSETS[i];
            
            int nx = recalc.x + offset.x;
            int ny = recalc.y + offset.y;
            int nz = recalc.z + offset.z;
            
            if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16 && nz >= 0 && nz < 16) {
                u8 neighborBlockId = section.getBlockId(static_cast<u8>(nx), static_cast<u8>(ny), static_cast<u8>(nz));
                if (neighborBlockId == 0) {
                    int neighborIndex = nx | (nz << 4) | (ny << 8);
                    int neighborLevel = section.getSkyLight().getVisible(neighborIndex);
                    maxFound = std::max(maxFound, neighborLevel - 1); // 其他方向减 1
                }
            }
        }
        
        // 计算新的光照等级
        int newLevel = std::max(0, maxFound);
        int oldIndex = recalc.x | (recalc.z << 4) | (recalc.y << 8);
        int oldLevel = section.getSkyLight().getVisible(oldIndex);
        
        if (newLevel > oldLevel) {
            section.getSkyLight().set(oldIndex, newLevel);
            // 重新传播这个新的光照
            propagateLight(section, recalc.x, recalc.y, recalc.z, newLevel);
        }
    }
    
    if (!updates.empty()) {
        NVE_CORE_DEBUG("Sky light propagation: {} updates", updates.size());
    }
}

/**
 * @brief 更新区块天空光照（完整实现）
 * @param section 区块
 */
void SkyStarLightEngine::updateLight(ChunkSection& section) {
    NVE_CORE_INFO("Updating sky light for chunk");
    
    // 1. 首先重置所有天空光照为 0
    for (int x = 0; x < 16; ++x) {
        for (int y = 0; y < 16; ++y) {
            for (int z = 0; z < 16; ++z) {
                int index = x | (z << 4) | (y << 8);
                section.getSkyLight().set(index, 0);
            }
        }
    }
    
    // 2. 从顶部开始向下传播天空光照
    std::queue<LightNode> initialNodes;
    
    for (int x = 0; x < 16; ++x) {
        for (int z = 0; z < 16; ++z) {
            // 从顶部向下查找第一个不透明的方块
            int y = 15;
            for (; y >= 0; --y) {
                u8 blockId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(y), static_cast<u8>(z));
                if (blockId != 0) {
                    break; // 找到不透明方块
                }
            }
            
            // 从此位置上方开始传播最大光照
            int startY = std::min(15, y + 1);
            if (startY >= 0) {
                // 检查上方所有的空气方块
                for (int fillY = startY; fillY < 16; ++fillY) {
                    u8 checkBlockId = section.getBlockId(static_cast<u8>(x), static_cast<u8>(fillY), static_cast<u8>(z));
                    if (checkBlockId == 0) {
                        int index = x | (z << 4) | (fillY << 8);
                        section.getSkyLight().set(index, MAX_LIGHT_LEVEL);
                        initialNodes.push(LightNode(x, fillY, z, MAX_LIGHT_LEVEL));
                    } else {
                        break;
                    }
                }
            }
        }
    }
    
    // 批量传播所有初始节点
    while (!initialNodes.empty()) {
        LightNode node = initialNodes.front();
        initialNodes.pop();
        propagateLight(section, node.x, node.y, node.z, node.level);
    }
    
    // 标记光照为脏
    section.setLightingDirty(true);
}

} // namespace world
} // namespace nve