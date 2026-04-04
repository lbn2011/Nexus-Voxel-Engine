#include "game/CameraSystem.hpp"
#include "core/LogManager.hpp"

namespace nve::game {

/**
 * @brief 更新相机系统
 * @param deltaTime 时间步长
 * @param entityManager 实体管理器
 * @param componentManager 组件管理器
 */
void CameraSystem::updateImpl(float deltaTime, ecs::EntityManager& entityManager, ecs::ComponentManager& componentManager) {
    for (u32 index = 0; index < entityManager.getAliveEntityCount() * 2; index++) {
        ecs::Entity entity = static_cast<ecs::Entity>(index);
        if (entityManager.isEntityValid(entity)) {
            auto* transform = componentManager.getComponent<ecs::TransformComponent>(entity);
            auto* camera = componentManager.getComponent<ecs::CameraComponent>(entity);
            
            if (transform && camera && camera->isActive) {
                processInput(deltaTime, *transform, *camera);
                processMouseMovement(*camera);
            }
        }
    }
}

/**
 * @brief 处理输入
 * @param deltaTime 时间步长
 * @param transform 变换组件
 * @param camera 相机组件
 */
void CameraSystem::processInput(float deltaTime, ecs::TransformComponent& transform, ecs::CameraComponent& camera) {
    auto& input = input::InputManager::getInstance();
    
    float speed = m_movementSpeed * deltaTime;

    if (input.isKeyPressed(input::Key::W)) {
        transform.position += camera.front * speed;
    }
    if (input.isKeyPressed(input::Key::S)) {
        transform.position -= camera.front * speed;
    }
    if (input.isKeyPressed(input::Key::A)) {
        transform.position -= camera.right * speed;
    }
    if (input.isKeyPressed(input::Key::D)) {
        transform.position += camera.right * speed;
    }
    if (input.isKeyPressed(input::Key::Space)) {
        transform.position += glm::vec3(0.0f, 1.0f, 0.0f) * speed;
    }
    if (input.isKeyPressed(input::Key::LeftShift)) {
        transform.position -= glm::vec3(0.0f, 1.0f, 0.0f) * speed;
    }

    if (input.isKeyJustPressed(input::Key::Escape)) {
        input.setMouseCursorMode(!input.isMouseCursorEnabled());
    }
}

/**
 * @brief 处理鼠标移动
 * @param camera 相机组件
 */
void CameraSystem::processMouseMovement(ecs::CameraComponent& camera) {
    auto& input = input::InputManager::getInstance();
    
    if (input.isMouseCursorEnabled()) {
        return;
    }

    glm::vec2 mouseDelta = input.getMouseDelta();
    
    if (mouseDelta.x != 0.0f || mouseDelta.y != 0.0f) {
        float xOffset = mouseDelta.x * m_mouseSensitivity;
        float yOffset = mouseDelta.y * m_mouseSensitivity;

        camera.yaw += xOffset;
        camera.pitch -= yOffset;

        if (camera.pitch > 89.0f) {
            camera.pitch = 89.0f;
        }
        if (camera.pitch < -89.0f) {
            camera.pitch = -89.0f;
        }

        camera.updateVectors();
    }
}

} // namespace nve::game
