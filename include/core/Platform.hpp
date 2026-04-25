#pragma once

#include "core/Types.hpp"
#include <string>
#include <filesystem>

namespace nve {

/**
 * @brief 平台类型枚举
 */
enum class PlatformType {
    Windows,    ///< Windows 平台
    Linux,      ///< Linux 平台
    macOS,      ///< macOS 平台
    Unknown     ///< 未知平台
};

/**
 * @brief 平台工具类，用于检测平台特性和提供平台特定的功能
 */
class Platform {
public:
    /**
     * @brief 获取当前平台类型
     * @return 当前平台类型
     */
    static PlatformType getPlatformType();

    /**
     * @brief 获取当前平台的名称
     * @return 当前平台的名称
     */
    static String getPlatformName();

    /**
     * @brief 检查是否为Windows平台
     * @return 是否为Windows平台
     */
    static bool isWindows();

    /**
     * @brief 检查是否为Linux平台
     * @return 是否为Linux平台
     */
    static bool isLinux();

    /**
     * @brief 检查是否为macOS平台
     * @return 是否为macOS平台
     */
    static bool isMacOS();

    /**
     * @brief 获取系统目录路径
     * @param type 目录类型
     * @return 目录路径
     */
    static std::filesystem::path getSystemPath(const String& type);

    /**
     * @brief 获取应用程序数据目录
     * @return 应用程序数据目录
     */
    static std::filesystem::path getAppDataPath();

    /**
     * @brief 获取临时目录
     * @return 临时目录
     */
    static std::filesystem::path getTempPath();

private:
    /**
     * @brief 构造函数
     */
    Platform() = default;

    /**
     * @brief 析构函数
     */
    ~Platform() = default;

    /**
     * @brief 初始化平台信息
     */
    static void initialize();

    static PlatformType m_platformType; ///< 当前平台类型
    static String m_platformName;      ///< 当前平台名称
    static bool m_initialized;         ///< 是否已初始化
};

} // namespace nve
