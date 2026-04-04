#pragma once

#include "core\Types.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace nve::ecs {

struct TransformComponent {
    glm::vec3 position;
    glm::quat rotation;
    glm::vec3 scale;

    TransformComponent() 
        : position(0.0f)
        , rotation(glm::identity<glm::quat>())
        , scale(1.0f) {}

    TransformComponent(const glm::vec3& pos, const glm::quat& rot = glm::identity<glm::quat>(), const glm::vec3& scl = glm::vec3(1.0f))
        : position(pos), rotation(rot), scale(scl) {}

    [[nodiscard]] glm::mat4 getMatrix() const {
        glm::mat4 translation = glm::translate(glm::mat4(1.0f), position);
        glm::mat4 rotationMat = glm::mat4_cast(rotation);
        glm::mat4 scaling = glm::scale(glm::mat4(1.0f), scale);
        return translation * rotationMat * scaling;
    }

    void setEulerAngles(const glm::vec3& euler) {
        rotation = glm::quat(euler);
    }

    [[nodiscard]] glm::vec3 getEulerAngles() const {
        return glm::eulerAngles(rotation);
    }

    void translate(const glm::vec3& delta) {
        position += delta;
    }

    void rotate(const glm::vec3& euler) {
        rotation = glm::quat(euler) * rotation;
    }
};

struct CameraComponent {
    glm::vec3 front;
    glm::vec3 up;
    glm::vec3 right;
    float fov;
    float aspectRatio;
    float nearPlane;
    float farPlane;
    float yaw;
    float pitch;
    bool isActive;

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

    [[nodiscard]] glm::mat4 getViewMatrix(const TransformComponent& transform) const {
        return glm::lookAt(transform.position, transform.position + front, up);
    }

    [[nodiscard]] glm::mat4 getProjectionMatrix() const {
        return glm::perspective(fov, aspectRatio, nearPlane, farPlane);
    }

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

struct PhysicsComponent {
    glm::vec3 velocity;
    glm::vec3 acceleration;
    float mass;
    float drag;
    bool isGrounded;
    bool hasGravity;
    bool isKinematic;

    PhysicsComponent()
        : velocity(0.0f)
        , acceleration(0.0f)
        , mass(1.0f)
        , drag(0.01f)
        , isGrounded(false)
        , hasGravity(true)
        , isKinematic(false) {}

    void applyForce(const glm::vec3& force) {
        if (!isKinematic) {
            acceleration += force / mass;
        }
    }
};

struct AABBComponent {
    glm::vec3 min;
    glm::vec3 max;

    AABBComponent()
        : min(-0.5f, -0.5f, -0.5f)
        , max(0.5f, 0.5f, 0.5f) {}

    AABBComponent(const glm::vec3& minPoint, const glm::vec3& maxPoint)
        : min(minPoint), max(maxPoint) {}

    [[nodiscard]] glm::vec3 getCenter() const {
        return (min + max) * 0.5f;
    }

    [[nodiscard]] glm::vec3 getSize() const {
        return max - min;
    }

    [[nodiscard]] glm::vec3 getHalfSize() const {
        return getSize() * 0.5f;
    }
};

struct NameComponent {
    String name;

    NameComponent() = default;
    explicit NameComponent(String n) : name(std::move(n)) {}
};

} // namespace nve::ecs
