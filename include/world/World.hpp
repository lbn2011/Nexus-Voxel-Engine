#pragma once

#include "core/Types.hpp"
#include "core/IntrusivePtr.hpp"
#include "world/Chunk.hpp"
#include <unordered_map>
#include <memory>

namespace nve::world {

/**
 * @brief 世界错误类型
 */
enum class WorldError {
    None = 0,
    ChunkCreationFailed,
    OutOfMemory
};

/**
 * @brief 世界类，管理游戏世界的区块和方块
 */
class World {
public:
    /**
     * @brief 构造函数
     */
    World();

    /**
     * @brief 获取区块
     * @param chunkX 区块 X 坐标
     * @param chunkZ 区块 Z 坐标
     * @return 区块指针，如果区块不存在则返回 nullptr
     */
    nve::core::IntrusivePtr<Chunk> getChunk(i32 chunkX, i32 chunkZ);

    /**
     * @brief 加载区块
     * @param chunkX 区块 X 坐标
     * @param chunkZ 区块 Z 坐标
     * @return 区块，如果加载失败则返回错误
     */
    Result<nve::core::IntrusivePtr<Chunk>, WorldError> loadChunk(i32 chunkX, i32 chunkZ);
    
    /**
     * @brief 卸载区块
     * @param chunkX 区块 X 坐标
     * @param chunkZ 区块 Z 坐标
     */
    void unloadChunk(i32 chunkX, i32 chunkZ);
    
    /**
     * @brief 卸载超出视距的区块
     * @param playerChunkX 玩家所在区块 X 坐标
     * @param playerChunkZ 玩家所在区块 Z 坐标
     * @param viewDistance 视距
     */
    void unloadDistantChunks(i32 playerChunkX, i32 playerChunkZ, i32 viewDistance);

    /**
     * @brief 获取方块 ID
     * @param worldX 世界 X 坐标
     * @param worldY 世界 Y 坐标
     * @param worldZ 世界 Z 坐标
     * @return 方块 ID
     */
    [[nodiscard]] u8 getBlockId(i32 worldX, i32 worldY, i32 worldZ) const;
    
    /**
     * @brief 设置方块 ID
     * @param worldX 世界 X 坐标
     * @param worldY 世界 Y 坐标
     * @param worldZ 世界 Z 坐标
     * @param id 方块 ID
     */
    void setBlockId(i32 worldX, i32 worldY, i32 worldZ, u8 id);

private:
    /**
     * @brief 将世界坐标转换为区块坐标
     * @param worldCoord 世界坐标
     * @return 区块坐标
     */
    static constexpr i32 worldToChunkCoord(i32 worldCoord) noexcept {
        return worldCoord >> 4;
    }

    /**
     * @brief 将世界坐标转换为区块内本地坐标
     * @param worldCoord 世界坐标
     * @return 区块内本地坐标
     */
    static constexpr i32 worldToLocalCoord(i32 worldCoord) noexcept {
        return worldCoord & 0xF;
    }

    /**
     * @brief 区块键结构，用于在哈希表中存储区块
     */
    struct ChunkKey {
        i32 x; ///< 区块 X 坐标
        i32 z; ///< 区块 Z 坐标

        /**
         * @brief 相等运算符
         * @param other 另一个区块键
         * @return 是否相等
         */
        bool operator==(const ChunkKey& other) const noexcept {
            return x == other.x && z == other.z;
        }
    };

    /**
     * @brief 区块键哈希结构，用于在哈希表中计算区块键的哈希值
     */
    struct ChunkKeyHash {
        /**
         * @brief 计算区块键的哈希值
         * @param key 区块键
         * @return 哈希值
         */
        size_t operator()(const ChunkKey& key) const noexcept {
            return (static_cast<u64>(key.x) << 32) | static_cast<u32>(key.z);
        }
    };

    std::unordered_map<ChunkKey, nve::core::IntrusivePtr<Chunk>, ChunkKeyHash> m_chunks; ///< 区块哈希表
};

} // namespace nve::world
