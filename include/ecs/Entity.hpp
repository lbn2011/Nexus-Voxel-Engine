#pragma once

#include "core/Types.hpp"

namespace nve::ecs {

using Entity = u64;

constexpr Entity INVALID_ENTITY = 0;
constexpr u32 ENTITY_INDEX_BITS = 32;
constexpr u32 ENTITY_GENERATION_BITS = 32;
constexpr Entity ENTITY_INDEX_MASK = (1ULL << ENTITY_INDEX_BITS) - 1;
constexpr Entity ENTITY_GENERATION_MASK = ~ENTITY_INDEX_MASK;

class EntityManager {
public:
    EntityManager();
    ~EntityManager() = default;

    Entity createEntity();
    void destroyEntity(Entity entity);
    
    [[nodiscard]] bool isEntityValid(Entity entity) const noexcept;
    [[nodiscard]] u32 getEntityIndex(Entity entity) const noexcept;
    [[nodiscard]] u32 getEntityGeneration(Entity entity) const noexcept;

    [[nodiscard]] usize getAliveEntityCount() const noexcept { return m_aliveCount; }

private:
    Entity makeEntity(u32 index, u32 generation) const noexcept;

    std::vector<u32> m_generations;
    std::vector<u32> m_freeIndices;
    usize m_aliveCount;
};

} // namespace nve::ecs
