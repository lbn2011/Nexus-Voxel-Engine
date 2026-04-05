#include "core/Platform.hpp"
#include "core/LogManager.hpp"
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#elif defined(__linux__)
#include <unistd.h>
#include <pwd.h>
#elif defined(__APPLE__)
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#endif

namespace nve {

// 静态成员初始化
PlatformType Platform::m_platformType = PlatformType::Unknown;
String Platform::m_platformName = "Unknown";
bool Platform::m_initialized = false;

/**
 * @brief 初始化平台信息
 */
void Platform::initialize() {
    if (m_initialized) {
        return;
    }

#ifdef _WIN32
    m_platformType = PlatformType::Windows;
    m_platformName = "Windows";
#elif defined(__linux__)
    m_platformType = PlatformType::Linux;
    m_platformName = "Linux";
#elif defined(__APPLE__)
    m_platformType = PlatformType::macOS;
    m_platformName = "macOS";
#else
    m_platformType = PlatformType::Unknown;
    m_platformName = "Unknown";
#endif

    m_initialized = true;
    NVE_CORE_INFO("Platform initialized: {}", m_platformName);
}

/**
 * @brief 获取当前平台类型
 * @return 当前平台类型
 */
PlatformType Platform::getPlatformType() {
    if (!m_initialized) {
        initialize();
    }
    return m_platformType;
}

/**
 * @brief 获取当前平台的名称
 * @return 当前平台的名称
 */
String Platform::getPlatformName() {
    if (!m_initialized) {
        initialize();
    }
    return m_platformName;
}

/**
 * @brief 检查是否为Windows平台
 * @return 是否为Windows平台
 */
bool Platform::isWindows() {
    return getPlatformType() == PlatformType::Windows;
}

/**
 * @brief 检查是否为Linux平台
 * @return 是否为Linux平台
 */
bool Platform::isLinux() {
    return getPlatformType() == PlatformType::Linux;
}

/**
 * @brief 检查是否为macOS平台
 * @return 是否为macOS平台
 */
bool Platform::isMacOS() {
    return getPlatformType() == PlatformType::macOS;
}

/**
 * @brief 获取系统目录路径
 * @param type 目录类型
 * @return 目录路径
 */
std::filesystem::path Platform::getSystemPath(const String& type) {
    if (!m_initialized) {
        initialize();
    }

    std::filesystem::path path;

    if (type == "appdata") {
        path = getAppDataPath();
    } else if (type == "temp") {
        path = getTempPath();
    }

    return path;
}

/**
 * @brief 获取应用程序数据目录
 * @return 应用程序数据目录
 */
std::filesystem::path Platform::getAppDataPath() {
    if (!m_initialized) {
        initialize();
    }

    std::filesystem::path path;

#ifdef _WIN32
    wchar_t* appDataPath = nullptr;
    if (SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appDataPath) == S_OK) {
        path = std::filesystem::path(appDataPath);
        CoTaskMemFree(appDataPath);
    }
#elif defined(__linux__)
    const char* home = getenv("HOME");
    if (home) {
        path = std::filesystem::path(home) / ".local" / "share";
    }
#elif defined(__APPLE__)
    const char* home = getenv("HOME");
    if (home) {
        path = std::filesystem::path(home) / "Library" / "Application Support";
    }
#endif

    // 确保路径存在
    if (!path.empty() && !std::filesystem::exists(path)) {
        std::filesystem::create_directories(path);
    }

    return path;
}

/**
 * @brief 获取临时目录
 * @return 临时目录
 */
std::filesystem::path Platform::getTempPath() {
    if (!m_initialized) {
        initialize();
    }

    std::filesystem::path path;

#ifdef _WIN32
    wchar_t tempPath[MAX_PATH] = {0};
    if (GetTempPathW(MAX_PATH, tempPath) > 0) {
        path = std::filesystem::path(tempPath);
    }
#elif defined(__linux__) || defined(__APPLE__)
    const char* temp = getenv("TMPDIR");
    if (temp) {
        path = std::filesystem::path(temp);
    } else {
        path = "/tmp";
    }
#endif

    return path;
}

} // namespace nve
