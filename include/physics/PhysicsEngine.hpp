#pragma once

#include "core/Types.hpp"
#include "ecs/Components.hpp"
#include "physics/AABB.hpp"
#include "physics/VoxelShape.hpp"
#include "world/World.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <unordered_set>
#include <memory>
#include <optional>

namespace nve {

namespace physics {

/**
 * @brief 物理实体结构
 */
struct PhysicsEntity {
    glm::vec3 position;        ///< 位置
    glm::vec3 velocity;        ///< 速度
    glm::vec3 size;            ///< 碰撞体尺寸
    float gravityScale;        ///< 重力缩放
    bool isOnGround;           ///< 是否在地面上
    bool isStatic;             ///< 是否是静态物体

    /**
     * @brief 获取 AABB
     */
    [[nodiscard]] AABB getAABB() const noexcept {
        return AABB(position - size * 0.5f, position + size * 0.5f);
    }
};

/**
 * @brief 物理引擎类，管理物理模拟和碰撞检测
 */
class PhysicsEngine {
private:
    world::World* m_world;                  ///< 世界指针
    std::vector<PhysicsEntity> m_entities;  ///< 物理实体列表
    float m_gravity;                        ///< 重力加速度
    float m_airResistance;                  ///< 空气阻力

public:
    /**
     * @brief 构造函数
     */
    explicit PhysicsEngine(float gravity = 9.81f, float airResistance = 0.01f);

    /**
     * @brief 设置世界指针
     */
    void setWorld(world::World* world) noexcept;

    /**
     * @brief 创建物理实体
     */
    size_t createEntity(
        const glm::vec3& position,
        const glm::vec3& size = glm::vec3(0.8f, 1.8f, 0.8f),
        float gravityScale = 1.0f,
        bool isStatic = false
    );

    /**
     * @brief 移除物理实体
     */
    void removeEntity(size_t index);

    /**
     * @brief 获取物理实体
     */
    [[nodiscard]] PhysicsEntity* getEntity(size_t index) noexcept;

    /**
     * @brief 更新物理模拟
     */
    void update(float deltaTime);

    /**
     * @brief 设置重力
     */
    void setGravity(float g) noexcept;

    /**
     * @brief 获取重力
     */
    [[nodiscard]] float getGravity() const noexcept;

    /**
     * @brief 设置空气阻力
     */
    void setAirResistance(float ar) noexcept;

    /**
     * @brief 获取空气阻力
     */
    [[nodiscard]] float getAirResistance() const noexcept;

    /**
     * @brief 获取所有实体数量
     */
    [[nodiscard]] size_t getEntityCount() const noexcept;

    /**
     * @brief 执行射线检测
     */
    [[nodiscard]] std::optional<VoxelShape::RayHit> raycast(
        const glm::vec3& origin,
        const glm::vec3& direction,
        float maxDistance
    ) const;

    /**
     * @brief 检查位置是否有地面
     */
    [[nodiscard]] bool checkGround(const glm::vec3& position, float height = 1.8f) const;

    /**
     * @brief 在指定 X, Z 位置的地面上创建实体
     * @param x X 坐标
     * @param z Z 坐标
     * @param size 实体尺寸
     * @param gravityScale 重力缩放
     * @param isStatic 是否是静态物体
     * @param fallbackY 如果找不到地面时的备用 Y 坐标
     * @return 实体 ID，如果创建失败则返回 std::nullopt
     */
    [[nodiscard]] std::optional<size_t> createEntityOnGround(
        float x,
        float z,
        const glm::vec3& size = glm::vec3(0.8f, 1.8f, 0.8f),
        float gravityScale = 1.0f,
        bool isStatic = false,
        float fallbackY = 100.0f
    );

private:
    /**
     * @brief 应用重力
     */
    void applyGravity(float deltaTime);

    /**
     * @brief 应用空气阻力
     */
    void applyAirResistance(float deltaTime);

    /**
     * @brief 移动并检测碰撞
     */
    void moveAndCollide(float deltaTime);
};

} // namespace physics
} // namespace nve
