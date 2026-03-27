#include "core/LogManager.hpp"
#include "core/Types.hpp"

int main() {
    using namespace nve;

    // 初始化日志系统
    LogManager::getInstance().initialize();

    NVE_CORE_INFO("========================================");
    NVE_CORE_INFO("Nexus Voxel Engine");
    NVE_CORE_INFO("A next-generation, high-performance, moddable C++ voxel engine.");
    NVE_CORE_INFO("========================================");

    NVE_CORE_INFO("Engine starting...");

    // TODO: 初始化 RHI
    // TODO: 初始化任务系统
    // TODO: 初始化世界
    // TODO: 主循环

    NVE_CORE_INFO("Engine shutting down...");

    // 关闭日志系统
    LogManager::getInstance().shutdown();

    return 0;
}
