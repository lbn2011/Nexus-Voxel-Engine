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
void LogManager::initialize() {
    // 创建 logs 目录
    std::filesystem::create_directories("logs");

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
    oss << "logs/nve_"
        << std::put_time(&localTime, "%Y%m%d_%H%M%S")
        << ".log";
    String logFileName = oss.str();

    // 创建控制台和文件 sink
    auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFileName, true);

    // 设置日志格式
    std::vector<spdlog::sink_ptr> sinks = { consoleSink, fileSink };
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%s:%#] [thread %t] %v");
    spdlog::set_level(spdlog::level::trace);

    // 创建各个 logger
    m_coreLogger = std::make_shared<spdlog::logger>("core", sinks.begin(), sinks.end());
    m_coreLogger->set_level(spdlog::level::trace);
    m_coreLogger->flush_on(spdlog::level::debug);

    m_renderLogger = std::make_shared<spdlog::logger>("render", sinks.begin(), sinks.end());
    m_renderLogger->set_level(spdlog::level::trace);
    m_renderLogger->flush_on(spdlog::level::debug);

    m_modLogger = std::make_shared<spdlog::logger>("mod", sinks.begin(), sinks.end());
    m_modLogger->set_level(spdlog::level::trace);
    m_modLogger->flush_on(spdlog::level::debug);

    m_ioLogger = std::make_shared<spdlog::logger>("io", sinks.begin(), sinks.end());
    m_ioLogger->set_level(spdlog::level::trace);
    m_ioLogger->flush_on(spdlog::level::debug);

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
