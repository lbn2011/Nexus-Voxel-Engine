#pragma once

#include "ecs/System.hpp"
#include "ecs/Components.hpp"
#include "input/InputManager.hpp"

namespace nve::game {

class CameraSystem : public ecs::System<ecs::TransformComponent, ecs::CameraComponent> {
public:
    CameraSystem() = default;
    ~CameraSystem() override = default;

    void setMovementSpeed(float speed) { m_movementSpeed = speed; }
    void setMouseSensitivity(float sensitivity) { m_mouseSensitivity = sensitivity; }

    void updateImpl(float deltaTime, ecs::EntityManager& entityManager, ecs::ComponentManager& componentManager) override;

private:
    void processInput(float deltaTime, ecs::TransformComponent& transform, ecs::CameraComponent& camera);
    void processMouseMovement(ecs::CameraComponent& camera);

    float m_movementSpeed = 10.0f;
    float m_mouseSensitivity = 0.1f;
};

} // namespace nve::game
