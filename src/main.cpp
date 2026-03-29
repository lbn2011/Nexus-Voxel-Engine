#include "core/LogManager.hpp"
#include "core/Types.hpp"
#include <FastNoise/FastNoise.h>

int main() {
    using namespace nve;

    // 初始化日志系统
    LogManager::getInstance().initialize();

    NVE_CORE_INFO("========================================");
    NVE_CORE_INFO("Nexus Voxel Engine");
    NVE_CORE_INFO("A next-generation, high-performance, moddable C++ voxel engine.");
    NVE_CORE_INFO("========================================");

    NVE_CORE_INFO("Engine starting...");

    // 测试 FastNoise2
    NVE_CORE_INFO("Testing FastNoise2...");
    auto simplex = FastNoise::New<FastNoise::Simplex>();
    
    if (simplex) {
        for (int x = 0; x < 5; x++) {
            for (int z = 0; z < 5; z++) {
                float value = simplex->GenSingle2D(x * 0.1f, z * 0.1f, 1337);
                NVE_CORE_INFO("Noise at ({}, {}): {:.4f}", x, z, value);
            }
        }
        NVE_CORE_INFO("FastNoise2 test completed successfully!");
    } else {
        NVE_CORE_ERROR("Failed to create FastNoise node!");
    }

    // TODO: 初始化 RHI
    // TODO: 初始化任务系统
    // TODO: 初始化世界
    // TODO: 主循环

    NVE_CORE_INFO("Engine shutting down...");

    // 关闭日志系统
    LogManager::getInstance().shutdown();

    return 0;
}
