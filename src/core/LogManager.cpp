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
 * @brief LogManager 构造函数，初始化占位 logger
 */
LogManager::LogManager() {
    // 先创建仅带控制台 sink 的占位 logger，确保早期日志不会丢失
    auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    std::vector<spdlog::sink_ptr> basicSinks = { consoleSink };
    
    // 设置默认日志格式
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%s:%#] [thread %t] %v");
    
    // 根据构建类型设置默认日志级别
    #ifdef NDEBUG
        spdlog::set_level(spdlog::level::info);
    #else
        spdlog::set_level(spdlog::level::debug);
    #endif

    // 创建各个基础 logger
    m_coreLogger = std::make_shared<spdlog::logger>("core", basicSinks.begin(), basicSinks.end());
    m_renderLogger = std::make_shared<spdlog::logger>("render", basicSinks.begin(), basicSinks.end());
    m_modLogger = std::make_shared<spdlog::logger>("mod", basicSinks.begin(), basicSinks.end());
    m_ioLogger = std::make_shared<spdlog::logger>("io", basicSinks.begin(), basicSinks.end());

    // 设置所有 logger 的级别和 flush 策略
    auto setLoggerConfig = [](std::shared_ptr<spdlog::logger>& logger) {
        #ifdef NDEBUG
            logger->set_level(spdlog::level::info);
            logger->flush_on(spdlog::level::info);
        #else
            logger->set_level(spdlog::level::debug);
            logger->flush_on(spdlog::level::debug);
        #endif
    };

    setLoggerConfig(m_coreLogger);
    setLoggerConfig(m_renderLogger);
    setLoggerConfig(m_modLogger);
    setLoggerConfig(m_ioLogger);

    // 设置默认 logger
    spdlog::set_default_logger(m_coreLogger);

    // 记录占位 logger 已创建（这是最早的日志）
    m_coreLogger->info("LogManager placeholder initialized (console-only)");
}

/**
 * @brief 初始化日志系统，替换为带文件 sink 的完整 logger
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
    std::vector<spdlog::sink_ptr> fullSinks = { consoleSink, fileSink };

    // 先替换 sink，保持 logger 名称不变
    auto replaceLoggerSinks = [](std::shared_ptr<spdlog::logger>& logger, const std::vector<spdlog::sink_ptr>& newSinks) {
        if (logger) {
            // 先刷新旧 sink，确保早期日志不会丢失
            logger->flush();
            
            // 清空并替换 sink
            logger->sinks().clear();
            for (const auto& sink : newSinks) {
                logger->sinks().push_back(sink);
            }
        }
    };

    replaceLoggerSinks(m_coreLogger, fullSinks);
    replaceLoggerSinks(m_renderLogger, fullSinks);
    replaceLoggerSinks(m_modLogger, fullSinks);
    replaceLoggerSinks(m_ioLogger, fullSinks);

    // 重新设置默认 logger
    spdlog::set_default_logger(m_coreLogger);

    NVE_CORE_INFO("LogManager fully initialized (console + file sink)");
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
