#pragma once

#include "core/Types.hpp"

namespace nve::ecs {

/**
 * @brief 实体类型，使用 64 位无符号整数表示
 */
using Entity = u64;

constexpr Entity INVALID_ENTITY = 0;              ///< 无效实体
constexpr u32 ENTITY_INDEX_BITS = 32;            ///< 实体索引位数
constexpr u32 ENTITY_GENERATION_BITS = 32;       ///< 实体世代位数
constexpr Entity ENTITY_INDEX_MASK = (1ULL << ENTITY_INDEX_BITS) - 1; ///< 实体索引掩码
constexpr Entity ENTITY_GENERATION_MASK = ~ENTITY_INDEX_MASK; ///< 实体世代掩码

/**
 * @brief 实体管理器类，用于创建和管理实体
 */
class EntityManager {
public:
    /**
     * @brief 构造函数
     */
    EntityManager();
    /**
     * @brief 析构函数
     */
    ~EntityManager() = default;

    /**
     * @brief 创建实体
     * @return 新创建的实体
     */
    Entity createEntity();
    /**
     * @brief 销毁实体
     * @param entity 要销毁的实体
     */
    void destroyEntity(Entity entity);
    
    /**
     * @brief 检查实体是否有效
     * @param entity 实体
     * @return 是否有效
     */
    [[nodiscard]] bool isEntityValid(Entity entity) const noexcept;
    /**
     * @brief 获取实体索引
     * @param entity 实体
     * @return 实体索引
     */
    [[nodiscard]] u32 getEntityIndex(Entity entity) const noexcept;
    /**
     * @brief 获取实体世代
     * @param entity 实体
     * @return 实体世代
     */
    [[nodiscard]] u32 getEntityGeneration(Entity entity) const noexcept;

    /**
     * @brief 获取存活实体数量
     * @return 存活实体数量
     */
    [[nodiscard]] usize getAliveEntityCount() const noexcept { return m_aliveCount; }

private:
    /**
     * @brief 创建实体
     * @param index 索引
     * @param generation 世代
     * @return 实体
     */
    Entity makeEntity(u32 index, u32 generation) const noexcept;

    std::vector<u32> m_generations; ///< 世代列表
    std::vector<u32> m_freeIndices; ///< 空闲索引列表
    usize m_aliveCount;             ///< 存活实体数量
};

} // namespace nve::ecs
