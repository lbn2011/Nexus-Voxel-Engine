#include "ecs\Entity.hpp"

namespace nve::ecs {

EntityManager::EntityManager()
    : m_aliveCount(0) {
}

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

void EntityManager::destroyEntity(Entity entity) {
    if (!isEntityValid(entity)) return;
    
    u32 index = getEntityIndex(entity);
    m_generations[index]++;
    m_freeIndices.push_back(index);
    m_aliveCount--;
}

bool EntityManager::isEntityValid(Entity entity) const noexcept {
    if (entity == INVALID_ENTITY) return false;
    
    u32 index = getEntityIndex(entity);
    u32 generation = getEntityGeneration(entity);
    
    if (index >= m_generations.size()) return false;
    return m_generations[index] == generation;
}

u32 EntityManager::getEntityIndex(Entity entity) const noexcept {
    return static_cast<u32>(entity & ENTITY_INDEX_MASK);
}

u32 EntityManager::getEntityGeneration(Entity entity) const noexcept {
    return static_cast<u32>((entity & ENTITY_GENERATION_MASK) >> ENTITY_INDEX_BITS);
}

Entity EntityManager::makeEntity(u32 index, u32 generation) const noexcept {
    return (static_cast<Entity>(generation) << ENTITY_INDEX_BITS) | index;
}

} // namespace nve::ecs
