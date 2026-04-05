#include "core/ConfigManager.hpp"
#include "core/LogManager.hpp"
#include <sstream>

namespace nve {

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

bool ConfigManager::initialize(const std::filesystem::path& configPath) {
    m_configPath = configPath;

    try {
        // 检查配置文件是否存在
        if (!std::filesystem::exists(m_configPath)) {
            NVE_CORE_WARN("Config file not found: {}", m_configPath.string());
            NVE_CORE_INFO("Creating default config file");
            
            // 根据构建类型设置默认调试UI值
            bool defaultDebugUI = true;
            #ifdef NDEBUG
                // Release 构建
                defaultDebugUI = false;
            #else
                // Debug 构建
                defaultDebugUI = true;
            #endif
            
            // 创建默认配置
            toml::value defaultConfig = toml::table({
                { "window", toml::table({
                    { "width", 1280 },
                    { "height", 720 },
                    { "title", "Nexus Voxel Engine" }
                })},
                { "player", toml::table({
                    { "name", "Player" },
                    { "spawn", toml::table({
                        { "x", 0.0 },
                        { "y", 20.0 },
                        { "z", 0.0 }
                    })}
                })},
                { "camera", toml::table({
                    { "initial_pitch", -45.0 },
                    { "movement_speed", 10.0 },
                    { "mouse_sensitivity", 0.002 }
                })},
                { "world", toml::table({
                    { "seed", 12345 }
                })},
                { "render", toml::table({
                    { "view_distance", 2 }
                })},
                { "game", toml::table({
                    { "debug_ui", defaultDebugUI },
                    { "selected_block_id", 3 }
                })}
            });
            
            // 写入默认配置文件
            try {
                std::ofstream configFile(m_configPath.string());
                if (configFile.is_open()) {
                    configFile << defaultConfig << std::endl;
                    configFile.close();
                    NVE_CORE_INFO("Default config file created: {}", m_configPath.string());
                } else {
                    NVE_CORE_ERROR("Failed to create default config file: {}", m_configPath.string());
                }
            } catch (const std::exception& e) {
                NVE_CORE_ERROR("Exception when creating default config file: {}", e.what());
            }
            
            m_config = defaultConfig;
            m_initialized = true;
            return true;
        }

        // 读取配置文件
        m_config = toml::parse(m_configPath.string());
        m_initialized = true;
        NVE_CORE_INFO("ConfigManager initialized with config file: {}", m_configPath.string());
        return true;
    } catch (const std::exception& e) {
        NVE_CORE_ERROR("Failed to initialize ConfigManager: {}", e.what());
        m_initialized = false;
        return false;
    }
}

void ConfigManager::shutdown() {
    if (m_initialized) {
        NVE_CORE_INFO("Shutting down ConfigManager...");
        m_initialized = false;
    }
}

std::vector<String> ConfigManager::parseKeyPath(const String& key) {
    std::vector<String> parts;
    std::stringstream ss(key);
    String part;

    while (std::getline(ss, part, '.')) {
        if (!part.empty()) {
            parts.push_back(part);
        }
    }

    return parts;
}

template <typename T>
T ConfigManager::getValue(const String& key, const T& defaultValue) {
    if (!m_initialized) {
        return defaultValue;
    }

    try {
        auto parts = parseKeyPath(key);
        if (parts.empty()) {
            return defaultValue;
        }

        const toml::value* current = &m_config;
        for (size_t i = 0; i < parts.size(); i++) {
            if (!current->is_table()) {
                return defaultValue;
            }

            const auto& table = current->as_table();
            auto it = table.find(parts[i]);
            if (it == table.end()) {
                return defaultValue;
            }

            if (i == parts.size() - 1) {
                // 最后一个部分，返回值
                return toml::get<T>(it->second);
            } else {
                // 不是最后一个部分，继续深入
                current = &it->second;
            }
        }

        return defaultValue;
    } catch (const std::exception& e) {
        NVE_CORE_WARN("Failed to get config value for key '{}': {}", key, e.what());
        return defaultValue;
    }
}

i32 ConfigManager::getInt(const String& key, i32 defaultValue) {
    i32 value = getValue(key, defaultValue);
    
    // 输入验证
    if (key == "window.width" || key == "window.height") {
        if (value <= 0) {
            NVE_CORE_WARN("Invalid {} value: {}, using default: {}", key, value, defaultValue);
            return defaultValue;
        }
    } else if (key == "render.view_distance") {
        if (value < 1 || value > 10) {
            NVE_CORE_WARN("Invalid {} value: {}, using default: {}", key, value, defaultValue);
            return defaultValue;
        }
    } else if (key == "game.selected_block_id") {
        if (value < 0 || value > 255) {
            NVE_CORE_WARN("Invalid {} value: {}, using default: {}", key, value, defaultValue);
            return defaultValue;
        }
    }
    
    return value;
}

float ConfigManager::getFloat(const String& key, float defaultValue) {
    float value = getValue(key, defaultValue);
    
    // 输入验证
    if (key == "camera.movement_speed" || key == "camera.mouse_sensitivity") {
        if (value <= 0.0f) {
            NVE_CORE_WARN("Invalid {} value: {}, using default: {}", key, value, defaultValue);
            return defaultValue;
        }
    } else if (key == "player.spawn.x" || key == "player.spawn.y" || key == "player.spawn.z") {
        // 位置值可以是任意浮点数，不需要验证
    }
    
    return value;
}

bool ConfigManager::getBool(const String& key, bool defaultValue) {
    return getValue(key, defaultValue);
}

String ConfigManager::getString(const String& key, const String& defaultValue) {
    String value = getValue(key, defaultValue);
    
    // 输入验证
    if (key == "window.title" || key == "player.name") {
        if (value.empty()) {
            NVE_CORE_WARN("Invalid {} value: empty string, using default: {}", key, defaultValue);
            return defaultValue;
        }
    }
    
    return value;
}

bool ConfigManager::contains(const String& key) {
    if (!m_initialized) {
        return false;
    }

    try {
        auto parts = parseKeyPath(key);
        if (parts.empty()) {
            return false;
        }

        const toml::value* current = &m_config;
        for (const auto& part : parts) {
            if (!current->is_table()) {
                return false;
            }

            const auto& table = current->as_table();
            auto it = table.find(part);
            if (it == table.end()) {
                return false;
            }

            current = &it->second;
        }

        return true;
    } catch (const std::exception& e) {
        NVE_CORE_WARN("Failed to check config key '{}': {}", key, e.what());
        return false;
    }
}

bool ConfigManager::reload() {
    NVE_CORE_INFO("Reloading config file: {}", m_configPath.string());
    return initialize(m_configPath);
}

} // namespace nve
