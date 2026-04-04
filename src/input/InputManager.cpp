#include "input/InputManager.hpp"
#include "core/LogManager.hpp"

namespace nve::input {

InputManager& InputManager::getInstance() {
    static InputManager instance;
    return instance;
}

void InputManager::initialize(GLFWwindow* window) {
    m_window = window;
    
    glfwSetWindowUserPointer(window, this);
    
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    
    NVE_CORE_INFO("InputManager initialized");
}

void InputManager::shutdown() {
    if (m_window) {
        glfwSetWindowUserPointer(m_window, nullptr);
        glfwSetKeyCallback(m_window, nullptr);
        glfwSetMouseButtonCallback(m_window, nullptr);
        glfwSetCursorPosCallback(m_window, nullptr);
        glfwSetScrollCallback(m_window, nullptr);
        m_window = nullptr;
    }
    NVE_CORE_INFO("InputManager shutdown");
}

void InputManager::update() {
    m_keyPrevious = m_keyCurrent;
    m_mouseButtonPrevious = m_mouseButtonCurrent;
    
    m_mouseDelta = m_mousePosition - m_mousePreviousPosition;
    m_mousePreviousPosition = m_mousePosition;
    
    m_scrollDelta = glm::vec2(0.0f);
}

bool InputManager::isKeyPressed(Key key) const {
    auto it = m_keyCurrent.find(key);
    return it != m_keyCurrent.end() && it->second;
}

bool InputManager::isKeyJustPressed(Key key) const {
    auto currentIt = m_keyCurrent.find(key);
    auto previousIt = m_keyPrevious.find(key);
    bool current = currentIt != m_keyCurrent.end() && currentIt->second;
    bool previous = previousIt != m_keyPrevious.end() && previousIt->second;
    return current && !previous;
}

bool InputManager::isKeyJustReleased(Key key) const {
    auto currentIt = m_keyCurrent.find(key);
    auto previousIt = m_keyPrevious.find(key);
    bool current = currentIt != m_keyCurrent.end() && currentIt->second;
    bool previous = previousIt != m_keyPrevious.end() && previousIt->second;
    return !current && previous;
}

bool InputManager::isMouseButtonPressed(MouseButton button) const {
    auto it = m_mouseButtonCurrent.find(button);
    return it != m_mouseButtonCurrent.end() && it->second;
}

bool InputManager::isMouseButtonJustPressed(MouseButton button) const {
    auto currentIt = m_mouseButtonCurrent.find(button);
    auto previousIt = m_mouseButtonPrevious.find(button);
    bool current = currentIt != m_mouseButtonCurrent.end() && currentIt->second;
    bool previous = previousIt != m_mouseButtonPrevious.end() && previousIt->second;
    return current && !previous;
}

bool InputManager::isMouseButtonJustReleased(MouseButton button) const {
    auto currentIt = m_mouseButtonCurrent.find(button);
    auto previousIt = m_mouseButtonPrevious.find(button);
    bool current = currentIt != m_mouseButtonCurrent.end() && currentIt->second;
    bool previous = previousIt != m_mouseButtonPrevious.end() && previousIt->second;
    return !current && previous;
}

void InputManager::setMouseCursorMode(bool enabled) {
    m_mouseCursorEnabled = enabled;
    if (m_window) {
        glfwSetInputMode(m_window, GLFW_CURSOR, 
            enabled ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    }
}

void InputManager::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    auto* manager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
    if (manager) {
        Key k = static_cast<Key>(key);
        manager->m_keyCurrent[k] = (action != GLFW_RELEASE);
    }
}

void InputManager::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    auto* manager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
    if (manager) {
        MouseButton b = static_cast<MouseButton>(button);
        manager->m_mouseButtonCurrent[b] = (action != GLFW_RELEASE);
    }
}

void InputManager::cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* manager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
    if (manager) {
        if (manager->m_firstMouse) {
            manager->m_mousePreviousPosition = glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
            manager->m_firstMouse = false;
        }
        manager->m_mousePosition = glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos));
    }
}

void InputManager::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    auto* manager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
    if (manager) {
        manager->m_scrollDelta = glm::vec2(static_cast<float>(xoffset), static_cast<float>(yoffset));
    }
}

} // namespace nve::input
