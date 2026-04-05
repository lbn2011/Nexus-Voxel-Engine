#include "input/InputManager.hpp"
#include "core/LogManager.hpp"

#ifdef NVE_PLATFORM_WINDOWS
#include <Windows.h>
#endif

namespace nve::input {

/**
 * @brief 获取 InputManager 单例实例
 * @return InputManager 引用
 */
InputManager& InputManager::getInstance() {
    static InputManager instance;
    return instance;
}

/**
 * @brief 初始化输入管理器
 * @param window GLFW 窗口
 */
void InputManager::initialize(GLFWwindow* window) {
    m_window = window;
    
    glfwSetWindowUserPointer(window, this);
    
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    
#ifdef NVE_PLATFORM_WINDOWS
    // 设置默认输入法为英文
    HKL hEnglishLayout = LoadKeyboardLayoutW(L"00000409", KLF_ACTIVATE);
    if (hEnglishLayout) {
        ActivateKeyboardLayout(hEnglishLayout, 0);
        NVE_CORE_INFO("Set default input method to English");
    } else {
        NVE_CORE_WARN("Failed to load English keyboard layout");
    }
#endif
    
    NVE_CORE_INFO("InputManager initialized");
}

/**
 * @brief 关闭输入管理器
 */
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

/**
 * @brief 更新输入状态
 */
void InputManager::update() {
    m_keyPrevious = m_keyCurrent;
    m_mouseButtonPrevious = m_mouseButtonCurrent;
    
    m_mouseDelta = m_mousePosition - m_mousePreviousPosition;
    m_mousePreviousPosition = m_mousePosition;
    
    m_scrollDelta = glm::vec2(0.0f);
}

/**
 * @brief 检查按键是否按下
 * @param key 按键
 * @return 是否按下
 */
bool InputManager::isKeyPressed(Key key) const {
    auto it = m_keyCurrent.find(key);
    return it != m_keyCurrent.end() && it->second;
}

/**
 * @brief 检查按键是否刚刚按下
 * @param key 按键
 * @return 是否刚刚按下
 */
bool InputManager::isKeyJustPressed(Key key) const {
    auto currentIt = m_keyCurrent.find(key);
    auto previousIt = m_keyPrevious.find(key);
    bool current = currentIt != m_keyCurrent.end() && currentIt->second;
    bool previous = previousIt != m_keyPrevious.end() && previousIt->second;
    return current && !previous;
}

/**
 * @brief 检查按键是否刚刚释放
 * @param key 按键
 * @return 是否刚刚释放
 */
bool InputManager::isKeyJustReleased(Key key) const {
    auto currentIt = m_keyCurrent.find(key);
    auto previousIt = m_keyPrevious.find(key);
    bool current = currentIt != m_keyCurrent.end() && currentIt->second;
    bool previous = previousIt != m_keyPrevious.end() && previousIt->second;
    return !current && previous;
}

/**
 * @brief 检查鼠标按键是否按下
 * @param button 鼠标按键
 * @return 是否按下
 */
bool InputManager::isMouseButtonPressed(MouseButton button) const {
    auto it = m_mouseButtonCurrent.find(button);
    return it != m_mouseButtonCurrent.end() && it->second;
}

/**
 * @brief 检查鼠标按键是否刚刚按下
 * @param button 鼠标按键
 * @return 是否刚刚按下
 */
bool InputManager::isMouseButtonJustPressed(MouseButton button) const {
    auto currentIt = m_mouseButtonCurrent.find(button);
    auto previousIt = m_mouseButtonPrevious.find(button);
    bool current = currentIt != m_mouseButtonCurrent.end() && currentIt->second;
    bool previous = previousIt != m_mouseButtonPrevious.end() && previousIt->second;
    return current && !previous;
}

/**
 * @brief 检查鼠标按键是否刚刚释放
 * @param button 鼠标按键
 * @return 是否刚刚释放
 */
bool InputManager::isMouseButtonJustReleased(MouseButton button) const {
    auto currentIt = m_mouseButtonCurrent.find(button);
    auto previousIt = m_mouseButtonPrevious.find(button);
    bool current = currentIt != m_mouseButtonCurrent.end() && currentIt->second;
    bool previous = previousIt != m_mouseButtonPrevious.end() && previousIt->second;
    return !current && previous;
}

/**
 * @brief 设置鼠标光标模式
 * @param enabled 是否启用光标
 */
void InputManager::setMouseCursorMode(bool enabled) {
    m_mouseCursorEnabled = enabled;
    if (m_window) {
        glfwSetInputMode(m_window, GLFW_CURSOR, 
            enabled ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    }
}

/**
 * @brief 键盘回调函数
 * @param window GLFW 窗口
 * @param key 按键
 * @param scancode 扫描码
 * @param action 动作
 * @param mods 修饰键
 */
void InputManager::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    auto* manager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
    if (manager) {
        Key k = static_cast<Key>(key);
        manager->m_keyCurrent[k] = (action != GLFW_RELEASE);
    }
}

/**
 * @brief 鼠标按键回调函数
 * @param window GLFW 窗口
 * @param button 鼠标按键
 * @param action 动作
 * @param mods 修饰键
 */
void InputManager::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    auto* manager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
    if (manager) {
        MouseButton b = static_cast<MouseButton>(button);
        manager->m_mouseButtonCurrent[b] = (action != GLFW_RELEASE);
    }
}

/**
 * @brief 鼠标位置回调函数
 * @param window GLFW 窗口
 * @param xpos X 位置
 * @param ypos Y 位置
 */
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

/**
 * @brief 鼠标滚轮回调函数
 * @param window GLFW 窗口
 * @param xoffset X 偏移
 * @param yoffset Y 偏移
 */
void InputManager::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    auto* manager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
    if (manager) {
        manager->m_scrollDelta = glm::vec2(static_cast<float>(xoffset), static_cast<float>(yoffset));
    }
}

} // namespace nve::input
