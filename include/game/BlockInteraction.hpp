#pragma once

#include "core/Types.hpp"
#include "world/World.hpp"
#include "ecs/Components.hpp"
#include <glm/glm.hpp>
#include <optional>

namespace nve::game {

struct RayHit {
    bool hit = false;
    glm::vec3 position;
    glm::vec3 normal;
    i32 chunkX;
    i32 chunkZ;
    u8 blockX;
    u8 blockY;
    u8 blockZ;
    u8 blockId;
};

class BlockInteraction {
public:
    BlockInteraction() = default;
    ~BlockInteraction() = default;

    void setMaxDistance(float distance) { m_maxDistance = distance; }

    [[nodiscard]] RayHit rayCast(
        world::World& world,
        const glm::vec3& origin,
        const glm::vec3& direction) const;

    bool placeBlock(
        world::World& world,
        const RayHit& hit,
        u8 blockId);

    bool breakBlock(
        world::World& world,
        const RayHit& hit);

private:
    float m_maxDistance = 6.0f;
    float m_stepSize = 0.1f;
};

} // namespace nve::game
