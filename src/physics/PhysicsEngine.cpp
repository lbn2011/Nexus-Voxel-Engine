#include "physics/PhysicsEngine.hpp"
#include "core/LogManager.hpp"
#include <algorithm>
#include <cmath>

namespace nve {

namespace physics {

// ============================================
// PhysicsEngine 实现
// ============================================

PhysicsEngine::PhysicsEngine(float gravity, float airResistance)
    : m_world(nullptr)
    , m_gravity(gravity)
    , m_airResistance(airResistance) {
    NVE_CORE_INFO("PhysicsEngine created with gravity = {} and airResistance = {}", gravity, airResistance);
}

void PhysicsEngine::setWorld(world::World* world) noexcept {
    m_world = world;
}

size_t PhysicsEngine::createEntity(
    const glm::vec3& position,
    const glm::vec3& size,
    float gravityScale,
    bool isStatic
) {
    PhysicsEntity entity;
    entity.position = position;
    entity.velocity = glm::vec3(0.0f);
    entity.size = size;
    entity.gravityScale = gravityScale;
    entity.isOnGround = false;
    entity.isStatic = isStatic;
    m_entities.push_back(entity);
    NVE_CORE_DEBUG("Created physics entity at position ({}, {}, {})", position.x, position.y, position.z);
    return m_entities.size() - 1;
}

void PhysicsEngine::removeEntity(size_t index) {
    if (index < m_entities.size()) {
        m_entities.erase(m_entities.begin() + index);
        NVE_CORE_DEBUG("Removed physics entity at index {}", index);
    }
}

PhysicsEntity* PhysicsEngine::getEntity(size_t index) noexcept {
    if (index < m_entities.size()) {
        return &m_entities[index];
    }
    return nullptr;
}

void PhysicsEngine::update(float deltaTime) {
    if (!m_world) {
        NVE_CORE_WARN("PhysicsEngine has no world set, skipping update");
        return;
    }

    // 限制 deltaTime 防止物理爆炸
    deltaTime = std::min(deltaTime, 0.1f);

    // 应用重力
    applyGravity(deltaTime);

    // 应用空气阻力
    applyAirResistance(deltaTime);

    // 移动并检测碰撞
    moveAndCollide(deltaTime);
}

void PhysicsEngine::setGravity(float g) noexcept {
    m_gravity = g;
}

float PhysicsEngine::getGravity() const noexcept {
    return m_gravity;
}

void PhysicsEngine::setAirResistance(float ar) noexcept {
    m_airResistance = ar;
}

float PhysicsEngine::getAirResistance() const noexcept {
    return m_airResistance;
}

size_t PhysicsEngine::getEntityCount() const noexcept {
    return m_entities.size();
}

std::optional<VoxelShape::RayHit> PhysicsEngine::raycast(
    const glm::vec3& origin,
    const glm::vec3& direction,
    float maxDistance
) const {
    if (m_world) {
        return m_world->raycast(origin, direction, maxDistance);
    }
    return std::nullopt;
}

bool PhysicsEngine::checkGround(const glm::vec3& position, float height) const {
    (void)height;
    if (!m_world) {
        return false;
    }

    // 检查脚下是否有方块
    AABB feetAABB(
        glm::vec3(position.x - 0.3f, position.y - 0.1f, position.z - 0.3f),
        glm::vec3(position.x + 0.3f, position.y, position.z + 0.3f)
    );

    auto colliders = m_world->getCollisionAABBs(feetAABB);
    return !colliders.empty();
}

// ============================================
// 私有方法实现
// ============================================

void PhysicsEngine::applyGravity(float deltaTime) {
    for (auto& entity : m_entities) {
        if (entity.isStatic) {
            continue;
        }
        entity.velocity.y -= m_gravity * entity.gravityScale * deltaTime;
    }
}

void PhysicsEngine::applyAirResistance(float deltaTime) {
    for (auto& entity : m_entities) {
        if (entity.isStatic) {
            continue;
        }
        entity.velocity *= (1.0f - m_airResistance * deltaTime);
    }
}

void PhysicsEngine::moveAndCollide(float deltaTime) {
    for (auto& entity : m_entities) {
        if (entity.isStatic) {
            continue;
        }

        // 先清除落地状态
        [[maybe_unused]] bool wasOnGround = entity.isOnGround;
        entity.isOnGround = false;

        glm::vec3 movement = entity.velocity * deltaTime;
        AABB aabb = entity.getAABB();

        // 与世界碰撞
        auto collision = m_world->moveAndCollide(aabb, movement);

        if (collision.collided) {
            // 应用碰撞校正
            entity.position += movement + collision.correction;

            // 处理各个轴的速度
            if (collision.normal.y > 0.5f) {
                // 落地
                entity.velocity.y = 0.0f;
                entity.isOnGround = true;
            } else if (collision.normal.y < -0.5f) {
                // 撞到头
                entity.velocity.y = 0.0f;
            }

            if (std::abs(collision.normal.x) > 0.5f) {
                entity.velocity.x = 0.0f;
            }

            if (std::abs(collision.normal.z) > 0.5f) {
                entity.velocity.z = 0.0f;
            }
        } else {
            // 没有碰撞，直接移动
            entity.position += movement;
        }

        // 如果碰撞检测没有标记为在地面上，再检查
        if (!entity.isOnGround) {
            entity.isOnGround = checkGround(entity.position, entity.size.y);
        }
    }
}

std::optional<size_t> PhysicsEngine::createEntityOnGround(
    float x,
    float z,
    const glm::vec3& size,
    float gravityScale,
    bool isStatic,
    float fallbackY
) {
    if (!m_world) {
        NVE_CORE_WARN("PhysicsEngine has no world set, cannot create entity on ground");
        return std::nullopt;
    }

    // 确定要查询的 X, Z 方块坐标
    i32 blockX = static_cast<i32>(std::floor(x));
    i32 blockZ = static_cast<i32>(std::floor(z));

    // 获取地面高度
    auto groundHeight = m_world->getGroundHeight(blockX, blockZ);
    
    float spawnY;
    if (groundHeight.has_value()) {
        // 找到地面，在地面上生成
        spawnY = static_cast<float>(groundHeight.value());
        NVE_CORE_INFO("Found ground at Y = {} for position ({}, {})", spawnY, x, z);
    } else {
        // 没找到地面，使用备用高度
        spawnY = fallbackY;
        NVE_CORE_WARN("Could not find ground for position ({}, {}), using fallback Y = {}", x, z, fallbackY);
    }

    // 确保实体的脚底在地面上（position 是中心位置）
    float finalY = spawnY + size.y * 0.5f;
    
    // 创建实体
    return createEntity(
        glm::vec3(x, finalY, z),
        size,
        gravityScale,
        isStatic
    );
}

} // namespace physics
} // namespace nve
