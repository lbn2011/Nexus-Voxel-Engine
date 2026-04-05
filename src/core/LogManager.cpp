#include "core/LogManager.hpp"
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <filesystem>

namespace nve {

/**
 * @brief 获取 LogManager 单例实例
 * @return LogManager 引用
 */
LogManager& LogManager::getInstance() {
    static LogManager instance;
    return instance;
}

/**
 * @brief 初始化日志系统
 */
void LogManager::initialize(const char* argv0) {
    // 获取可执行文件所在目录
    std::filesystem::path exePath = std::filesystem::canonical(std::filesystem::path(argv0)).parent_path();
    std::filesystem::path logsDir = exePath / "logs";
    
    // 创建 logs 目录
    std::filesystem::create_directories(logsDir);

    // 生成带时间戳的日志文件名
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::tm localTime;
#ifdef _WIN32
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif

    std::ostringstream oss;
    oss << logsDir.string() << "/nve_"
        << std::put_time(&localTime, "%Y%m%d_%H%M%S")
        << ".log";
    String logFileName = oss.str();

    // 创建控制台和文件 sink
    auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFileName, true);

    // 设置日志格式
    std::vector<spdlog::sink_ptr> sinks = { consoleSink, fileSink };
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%s:%#] [thread %t] %v");

    // 根据构建类型设置日志级别
    #ifdef NDEBUG
        // Release 构建
        spdlog::set_level(spdlog::level::info);
    #else
        // Debug 构建
        spdlog::set_level(spdlog::level::debug);
    #endif

    // 创建各个 logger
    m_coreLogger = std::make_shared<spdlog::logger>("core", sinks.begin(), sinks.end());
    #ifdef NDEBUG
        m_coreLogger->set_level(spdlog::level::info);
        m_coreLogger->flush_on(spdlog::level::info);
    #else
        m_coreLogger->set_level(spdlog::level::debug);
        m_coreLogger->flush_on(spdlog::level::debug);
    #endif

    m_renderLogger = std::make_shared<spdlog::logger>("render", sinks.begin(), sinks.end());
    #ifdef NDEBUG
        m_renderLogger->set_level(spdlog::level::info);
        m_renderLogger->flush_on(spdlog::level::info);
    #else
        m_renderLogger->set_level(spdlog::level::debug);
        m_renderLogger->flush_on(spdlog::level::debug);
    #endif

    m_modLogger = std::make_shared<spdlog::logger>("mod", sinks.begin(), sinks.end());
    #ifdef NDEBUG
        m_modLogger->set_level(spdlog::level::info);
        m_modLogger->flush_on(spdlog::level::info);
    #else
        m_modLogger->set_level(spdlog::level::debug);
        m_modLogger->flush_on(spdlog::level::debug);
    #endif

    m_ioLogger = std::make_shared<spdlog::logger>("io", sinks.begin(), sinks.end());
    #ifdef NDEBUG
        m_ioLogger->set_level(spdlog::level::info);
        m_ioLogger->flush_on(spdlog::level::info);
    #else
        m_ioLogger->set_level(spdlog::level::debug);
        m_ioLogger->flush_on(spdlog::level::debug);
    #endif

    // 注册为默认 logger（可选）
    spdlog::set_default_logger(m_coreLogger);

    NVE_CORE_INFO("LogManager initialized");
    NVE_CORE_INFO("Log file: {}", logFileName);
}

/**
 * @brief 关闭日志系统
 */
void LogManager::shutdown() {
    NVE_CORE_INFO("Shutting down LogManager...");
    
    if (m_coreLogger) m_coreLogger->flush();
    if (m_renderLogger) m_renderLogger->flush();
    if (m_modLogger) m_modLogger->flush();
    if (m_ioLogger) m_ioLogger->flush();
    
    spdlog::drop_all();
}

} // namespace nve
