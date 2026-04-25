#pragma once

#include "core/Types.hpp"
#include "core/SWMRNibbleArray.hpp"
#include "world/ChunkSection.hpp"
#include <array>
#include <glm/glm.hpp>

namespace nve {
namespace world {
class World; ///< 世界类前向声明

enum class AxisDirection {
    POSITIVE_X = 0,
    NEGATIVE_X = 1,
    POSITIVE_Z = 2,
    NEGATIVE_Z = 3,
    POSITIVE_Y = 4,
    NEGATIVE_Y = 5
};

class StarLightEngine {
protected:
    static constexpr int MAX_LIGHT_LEVEL = 15;
    static constexpr int MIN_LIGHT_LEVEL = 0;
    
    static constexpr std::array<glm::ivec3, 6> DIRECTION_OFFSETS = {
        glm::ivec3(1, 0, 0),   // POSITIVE_X
        glm::ivec3(-1, 0, 0),  // NEGATIVE_X
        glm::ivec3(0, 0, 1),   // POSITIVE_Z
        glm::ivec3(0, 0, -1),  // NEGATIVE_Z
        glm::ivec3(0, 1, 0),   // POSITIVE_Y
        glm::ivec3(0, -1, 0)   // NEGATIVE_Y
    };
    
    static constexpr std::array<AxisDirection, 6> OPPOSITE_DIRECTIONS = {
        AxisDirection::NEGATIVE_X,
        AxisDirection::POSITIVE_X,
        AxisDirection::NEGATIVE_Z,
        AxisDirection::POSITIVE_Z,
        AxisDirection::NEGATIVE_Y,
        AxisDirection::POSITIVE_Y
    };
    
    static constexpr std::array<u64, 6> EVERYTHING_BUT_THIS_DIRECTION = {
        0xFFFFFFFB, // ~(1 << POSITIVE_X)
        0xFFFFFFF7, // ~(1 << NEGATIVE_X)
        0xFFFFFFEF, // ~(1 << POSITIVE_Z)
        0xFFFFFFDF, // ~(1 << NEGATIVE_Z)
        0xFFFFFFBF, // ~(1 << POSITIVE_Y)
        0xFFFFFF7F  // ~(1 << NEGATIVE_Y)
    };
    
    static constexpr std::array<u64, 6> EVERYTHING_BUT_THE_OPPOSITE_DIRECTION = {
        0xFFFFFFF7, // ~(1 << NEGATIVE_X)
        0xFFFFFFFB, // ~(1 << POSITIVE_X)
        0xFFFFFFDF, // ~(1 << NEGATIVE_Z)
        0xFFFFFFEF, // ~(1 << POSITIVE_Z)
        0xFFFFFF7F, // ~(1 << NEGATIVE_Y)
        0xFFFFFFBF  // ~(1 << POSITIVE_Y)
    };
    
    /**
     * @brief 方块发光等级表（对应方块ID）
     */
    static constexpr std::array<int, 256> EMISSIVE_LEVELS = []() {
        std::array<int, 256> arr = {};
        arr.fill(0);
        arr[1] = 15; // 火把
        arr[2] = 14; // 灯笼
        arr[3] = 12; // 萤石
        arr[4] = 8;  // 红石火把（亮）
        arr[5] = 14; // 南瓜灯
        arr[6] = 13; // 海晶灯
        arr[7] = 10; // 发光黑曜石
        arr[8] = 7;  // 岩浆块
        arr[9] = 15; // 信标
        return arr;
    }();
    
    bool skylightPropagator;
    int emittedLightMask;
    
    World* world; ///< 世界引用
    ChunkSection* sectionCache[3 * 3 * 16]; // 3x3x16 cache
    SWMRNibbleArray* nibbleCache[3 * 3 * 16];
    bool notifyUpdateCache[3 * 3 * 16];
    
    int encodeOffsetX, encodeOffsetY, encodeOffsetZ;
    int coordinateOffset;
    int chunkOffsetX, chunkOffsetY, chunkOffsetZ;
    int chunkIndexOffset, chunkSectionIndexOffset;
    
    void clearCache();
    ChunkSection* getSection(int x, int y, int z);
    SWMRNibbleArray* getNibbleArray(int x, int y, int z);
    int getLightLevel(int x, int y, int z);
    void setLightLevel(int x, int y, int z, int level);
    
public:
    /**
     * @brief 构造函数
     * @param skylightPropagator 是否为天空光照传播器
     * @param world 世界指针
     */
    explicit StarLightEngine(bool skylightPropagator, World* world = nullptr);
    virtual ~StarLightEngine() = default;
    
    /**
     * @brief 设置世界指针
     * @param world 世界指针
     */
    void setWorld(World* world);
    
    virtual void propagateLight(ChunkSection& section, int x, int y, int z, int level) = 0;
    virtual void updateLight(ChunkSection& section) = 0;
    
    static AxisDirection getOppositeDirection(AxisDirection dir);
    static glm::ivec3 getDirectionOffset(AxisDirection dir);
    static u64 getEverythingButThisDirection(AxisDirection dir);
    static u64 getEverythingButTheOppositeDirection(AxisDirection dir);
};

class BlockStarLightEngine : public StarLightEngine {
public:
    BlockStarLightEngine();
    void propagateLight(ChunkSection& section, int x, int y, int z, int level) override;
    void updateLight(ChunkSection& section) override;
};

class SkyStarLightEngine : public StarLightEngine {
public:
    SkyStarLightEngine();
    void propagateLight(ChunkSection& section, int x, int y, int z, int level) override;
    void updateLight(ChunkSection& section) override;
};

} // namespace world
} // namespace nve