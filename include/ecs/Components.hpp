#pragma once

#include "core\Types.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace nve::ecs {

/**
 * @brief 变换组件，用于存储实体的位置、旋转和缩放
 */
struct TransformComponent {
    glm::vec3 position; ///< 位置
    glm::quat rotation; ///< 旋转
    glm::vec3 scale;    ///< 缩放

    /**
     * @brief 构造函数
     */
    TransformComponent() 
        : position(0.0f)
        , rotation(glm::identity<glm::quat>())
        , scale(1.0f) {}

    /**
     * @brief 构造函数
     * @param pos 位置
     * @param rot 旋转
     * @param scl 缩放
     */
    TransformComponent(const glm::vec3& pos, const glm::quat& rot = glm::identity<glm::quat>(), const glm::vec3& scl = glm::vec3(1.0f))
        : position(pos), rotation(rot), scale(scl) {}

    /**
     * @brief 获取变换矩阵
     * @return 变换矩阵
     */
    [[nodiscard]] glm::mat4 getMatrix() const {
        glm::mat4 translation = glm::translate(glm::mat4(1.0f), position);
        glm::mat4 rotationMat = glm::mat4_cast(rotation);
        glm::mat4 scaling = glm::scale(glm::mat4(1.0f), scale);
        return translation * rotationMat * scaling;
    }

    /**
     * @brief 设置欧拉角
     * @param euler 欧拉角
     */
    void setEulerAngles(const glm::vec3& euler) {
        rotation = glm::quat(euler);
    }

    /**
     * @brief 获取欧拉角
     * @return 欧拉角
     */
    [[nodiscard]] glm::vec3 getEulerAngles() const {
        return glm::eulerAngles(rotation);
    }

    /**
     * @brief 平移
     * @param delta 位移
     */
    void translate(const glm::vec3& delta) {
        position += delta;
    }

    /**
     * @brief 旋转
     * @param euler 欧拉角
     */
    void rotate(const glm::vec3& euler) {
        rotation = glm::quat(euler) * rotation;
    }
};

/**
 * @brief 相机组件，用于存储相机参数
 */
struct CameraComponent {
    glm::vec3 front;       ///< 前向向量
    glm::vec3 up;          ///< 上向向量
    glm::vec3 right;       ///< 右向向量
    float fov;             ///< 视场角
    float aspectRatio;     ///< 宽高比
    float nearPlane;       ///< 近平面
    float farPlane;        ///< 远平面
    float yaw;             ///< 偏航角
    float pitch;           ///< 俯仰角
    bool isActive;         ///< 是否激活

    /**
     * @brief 构造函数
     */
    CameraComponent()
        : front(0.0f, 0.0f, -1.0f)
        , up(0.0f, 1.0f, 0.0f)
        , right(1.0f, 0.0f, 0.0f)
        , fov(glm::radians(45.0f))
        , aspectRatio(16.0f / 9.0f)
        , nearPlane(0.1f)
        , farPlane(1000.0f)
        , yaw(-90.0f)
        , pitch(0.0f)
        , isActive(true) {}

    /**
     * @brief 获取视图矩阵
     * @param transform 变换组件
     * @return 视图矩阵
     */
    [[nodiscard]] glm::mat4 getViewMatrix(const TransformComponent& transform) const {
        return glm::lookAt(transform.position, transform.position + front, up);
    }

    /**
     * @brief 获取投影矩阵
     * @return 投影矩阵
     */
    [[nodiscard]] glm::mat4 getProjectionMatrix() const {
        return glm::perspective(fov, aspectRatio, nearPlane, farPlane);
    }

    /**
     * @brief 更新向量
     */
    void updateVectors() {
        glm::vec3 newFront;
        newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        newFront.y = sin(glm::radians(pitch));
        newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front = glm::normalize(newFront);
        right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
        up = glm::normalize(glm::cross(right, front));
    }
};

/**
 * @brief 物理组件，用于存储物理参数
 */
struct PhysicsComponent {
    glm::vec3 velocity;      ///< 速度
    glm::vec3 acceleration;  ///< 加速度
    float mass;              ///< 质量
    float drag;              ///< 阻力
    bool isGrounded;         ///< 是否接地
    bool hasGravity;         ///< 是否受重力影响
    bool isKinematic;        ///< 是否运动学

    /**
     * @brief 构造函数
     */
    PhysicsComponent()
        : velocity(0.0f)
        , acceleration(0.0f)
        , mass(1.0f)
        , drag(0.01f)
        , isGrounded(false)
        , hasGravity(true)
        , isKinematic(false) {}

    /**
     * @brief 施加力
     * @param force 力
     */
    void applyForce(const glm::vec3& force) {
        if (!isKinematic) {
            acceleration += force / mass;
        }
    }
};

/**
 * @brief 轴对齐包围盒组件，用于碰撞检测
 */
struct AABBComponent {
    glm::vec3 min; ///< 最小点
    glm::vec3 max; ///< 最大点

    /**
     * @brief 构造函数
     */
    AABBComponent()
        : min(-0.5f, -0.5f, -0.5f)
        , max(0.5f, 0.5f, 0.5f) {}

    /**
     * @brief 构造函数
     * @param minPoint 最小点
     * @param maxPoint 最大点
     */
    AABBComponent(const glm::vec3& minPoint, const glm::vec3& maxPoint)
        : min(minPoint), max(maxPoint) {}

    /**
     * @brief 获取中心点
     * @return 中心点
     */
    [[nodiscard]] glm::vec3 getCenter() const {
        return (min + max) * 0.5f;
    }

    /**
     * @brief 获取大小
     * @return 大小
     */
    [[nodiscard]] glm::vec3 getSize() const {
        return max - min;
    }

    /**
     * @brief 获取半大小
     * @return 半大小
     */
    [[nodiscard]] glm::vec3 getHalfSize() const {
        return getSize() * 0.5f;
    }
};

/**
 * @brief 名称组件，用于存储实体名称
 */
struct NameComponent {
    String name; ///< 名称

    /**
     * @brief 构造函数
     */
    NameComponent() = default;
    /**
     * @brief 构造函数
     * @param n 名称
     */
    explicit NameComponent(String n) : name(std::move(n)) {}
};

} // namespace nve::ecs
