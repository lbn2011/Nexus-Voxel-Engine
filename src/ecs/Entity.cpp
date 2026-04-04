#include "ecs\Entity.hpp"

namespace nve::ecs {

/**
 * @brief EntityManager 构造函数
 */
EntityManager::EntityManager()
    : m_aliveCount(0) {
}

/**
 * @brief 创建实体
 * @return 创建的实体
 */
Entity EntityManager::createEntity() {
    u32 index;
    
    if (!m_freeIndices.empty()) {
        index = m_freeIndices.back();
        m_freeIndices.pop_back();
    } else {
        index = static_cast<u32>(m_generations.size());
        m_generations.push_back(0);
    }
    
    m_aliveCount++;
    return makeEntity(index, m_generations[index]);
}

/**
 * @brief 销毁实体
 * @param entity 要销毁的实体
 */
void EntityManager::destroyEntity(Entity entity) {
    if (!isEntityValid(entity)) return;
    
    u32 index = getEntityIndex(entity);
    m_generations[index]++;
    m_freeIndices.push_back(index);
    m_aliveCount--;
}

/**
 * @brief 检查实体是否有效
 * @param entity 要检查的实体
 * @return 是否有效
 */
bool EntityManager::isEntityValid(Entity entity) const noexcept {
    if (entity == INVALID_ENTITY) return false;
    
    u32 index = getEntityIndex(entity);
    u32 generation = getEntityGeneration(entity);
    
    if (index >= m_generations.size()) return false;
    return m_generations[index] == generation;
}

/**
 * @brief 获取实体索引
 * @param entity 实体
 * @return 索引
 */
u32 EntityManager::getEntityIndex(Entity entity) const noexcept {
    return static_cast<u32>(entity & ENTITY_INDEX_MASK);
}

/**
 * @brief 获取实体世代
 * @param entity 实体
 * @return 世代
 */
u32 EntityManager::getEntityGeneration(Entity entity) const noexcept {
    return static_cast<u32>((entity & ENTITY_GENERATION_MASK) >> ENTITY_INDEX_BITS);
}

/**
 * @brief 创建实体对象
 * @param index 索引
 * @param generation 世代
 * @return 实体
 */
Entity EntityManager::makeEntity(u32 index, u32 generation) const noexcept {
    return (static_cast<Entity>(generation) << ENTITY_INDEX_BITS) | index;
}

} // namespace nve::ecs
