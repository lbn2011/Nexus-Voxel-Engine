#pragma once

#include "core/Types.hpp"
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <memory>

namespace nve {

/**
 * @brief 日志管理器类，负责管理系统日志
 */
class LogManager {
public:
    /**
     * @brief 获取单例实例
     * @return 日志管理器实例
     */
    static LogManager& getInstance();

    // 禁用拷贝
    LogManager(const LogManager&) = delete;
    LogManager& operator=(const LogManager&) = delete;

    /**
     * @brief 初始化日志系统
     * @param argv0 可执行文件路径
     */
    void initialize(const char* argv0);

    /**
     * @brief 关闭日志系统
     */
    void shutdown();

    /**
     * @brief 获取核心日志器
     * @return 核心日志器
     */
    std::shared_ptr<spdlog::logger> getCoreLogger() { return m_coreLogger; }
    /**
     * @brief 获取渲染日志器
     * @return 渲染日志器
     */
    std::shared_ptr<spdlog::logger> getRenderLogger() { return m_renderLogger; }
    /**
     * @brief 获取模组日志器
     * @return 模组日志器
     */
    std::shared_ptr<spdlog::logger> getModLogger() { return m_modLogger; }
    /**
     * @brief 获取 IO 日志器
     * @return IO 日志器
     */
    std::shared_ptr<spdlog::logger> getIOLogger() { return m_ioLogger; }

private:
    /**
     * @brief 构造函数（初始化占位 logger）
     */
    LogManager();
    /**
     * @brief 析构函数
     */
    ~LogManager() = default;

    std::shared_ptr<spdlog::logger> m_coreLogger;   ///< 核心日志器
    std::shared_ptr<spdlog::logger> m_renderLogger; ///< 渲染日志器
    std::shared_ptr<spdlog::logger> m_modLogger;    ///< 模组日志器
    std::shared_ptr<spdlog::logger> m_ioLogger;     ///< IO 日志器
};

} // namespace nve

// 日志宏（logger 永远非空，简化实现）
#define NVE_CORE_TRACE(...)    ::nve::LogManager::getInstance().getCoreLogger()->trace(__VA_ARGS__)
#define NVE_CORE_DEBUG(...)    ::nve::LogManager::getInstance().getCoreLogger()->debug(__VA_ARGS__)
#define NVE_CORE_INFO(...)     ::nve::LogManager::getInstance().getCoreLogger()->info(__VA_ARGS__)
#define NVE_CORE_WARN(...)     ::nve::LogManager::getInstance().getCoreLogger()->warn(__VA_ARGS__)
#define NVE_CORE_ERROR(...)    ::nve::LogManager::getInstance().getCoreLogger()->error(__VA_ARGS__)
#define NVE_CORE_CRITICAL(...) ::nve::LogManager::getInstance().getCoreLogger()->critical(__VA_ARGS__)

#define NVE_RENDER_TRACE(...)    ::nve::LogManager::getInstance().getRenderLogger()->trace(__VA_ARGS__)
#define NVE_RENDER_DEBUG(...)    ::nve::LogManager::getInstance().getRenderLogger()->debug(__VA_ARGS__)
#define NVE_RENDER_INFO(...)     ::nve::LogManager::getInstance().getRenderLogger()->info(__VA_ARGS__)
#define NVE_RENDER_WARN(...)     ::nve::LogManager::getInstance().getRenderLogger()->warn(__VA_ARGS__)
#define NVE_RENDER_ERROR(...)    ::nve::LogManager::getInstance().getRenderLogger()->error(__VA_ARGS__)
#define NVE_RENDER_CRITICAL(...) ::nve::LogManager::getInstance().getRenderLogger()->critical(__VA_ARGS__)

#define NVE_MOD_TRACE(...)    ::nve::LogManager::getInstance().getModLogger()->trace(__VA_ARGS__)
#define NVE_MOD_DEBUG(...)    ::nve::LogManager::getInstance().getModLogger()->debug(__VA_ARGS__)
#define NVE_MOD_INFO(...)     ::nve::LogManager::getInstance().getModLogger()->info(__VA_ARGS__)
#define NVE_MOD_WARN(...)     ::nve::LogManager::getInstance().getModLogger()->warn(__VA_ARGS__)
#define NVE_MOD_ERROR(...)    ::nve::LogManager::getInstance().getModLogger()->error(__VA_ARGS__)
#define NVE_MOD_CRITICAL(...) ::nve::LogManager::getInstance().getModLogger()->critical(__VA_ARGS__)

#define NVE_IO_TRACE(...)    ::nve::LogManager::getInstance().getIOLogger()->trace(__VA_ARGS__)
#define NVE_IO_DEBUG(...)    ::nve::LogManager::getInstance().getIOLogger()->debug(__VA_ARGS__)
#define NVE_IO_INFO(...)     ::nve::LogManager::getInstance().getIOLogger()->info(__VA_ARGS__)
#define NVE_IO_WARN(...)     ::nve::LogManager::getInstance().getIOLogger()->warn(__VA_ARGS__)
#define NVE_IO_ERROR(...)    ::nve::LogManager::getInstance().getIOLogger()->error(__VA_ARGS__)
#define NVE_IO_CRITICAL(...) ::nve::LogManager::getInstance().getIOLogger()->critical(__VA_ARGS__)
