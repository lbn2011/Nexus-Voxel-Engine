#pragma once

#include "core/Utilities.hpp"
#include <toml.hpp>
#include <filesystem>
#include <optional>

namespace nve {

/**
 * @brief 配置文件管理器
 * @details 负责读取和管理游戏配置文件，支持 TOML 格式
 */
class ConfigManager {
public:
    /**
     * @brief 获取 ConfigManager 单例实例
     * @return ConfigManager 引用
     */
    static ConfigManager& getInstance();

    /**
     * @brief 初始化配置管理器
     * @param configPath 配置文件路径
     * @return 初始化是否成功
     */
    bool initialize(const std::filesystem::path& configPath = "config.toml");

    /**
     * @brief 关闭配置管理器
     */
    void shutdown();

    /**
     * @brief 获取整数值
     * @param key 配置键路径，如 "window.width"
     * @param defaultValue 默认值
     * @return 配置值或默认值
     */
    i32 getInt(const String& key, i32 defaultValue = 0);

    /**
     * @brief 获取浮点数值
     * @param key 配置键路径，如 "graphics.fov"
     * @param defaultValue 默认值
     * @return 配置值或默认值
     */
    float getFloat(const String& key, float defaultValue = 0.0f);

    /**
     * @brief 获取布尔值
     * @param key 配置键路径，如 "debug.enable"
     * @param defaultValue 默认值
     * @return 配置值或默认值
     */
    bool getBool(const String& key, bool defaultValue = false);

    /**
     * @brief 获取字符串值
     * @param key 配置键路径，如 "window.title"
     * @param defaultValue 默认值
     * @return 配置值或默认值
     */
    String getString(const String& key, const String& defaultValue = "");

    /**
     * @brief 检查配置键是否存在
     * @param key 配置键路径
     * @return 是否存在
     */
    bool contains(const String& key);

    /**
     * @brief 重新加载配置文件
     * @return 加载是否成功
     */
    bool reload();

private:
    ConfigManager() = default;
    ~ConfigManager() = default;

    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    /**
     * @brief 解析键路径
     * @param key 键路径，如 "window.width"
     * @return 键路径的各个部分
     */
    std::vector<String> parseKeyPath(const String& key);

    /**
     * @brief 获取配置值
     * @tparam T 值类型
     * @param key 配置键路径
     * @param defaultValue 默认值
     * @return 配置值或默认值
     */
    template <typename T>
    T getValue(const String& key, const T& defaultValue);

    std::filesystem::path m_configPath;
    toml::value m_config;
    bool m_initialized = false;
};

} // namespace nve
