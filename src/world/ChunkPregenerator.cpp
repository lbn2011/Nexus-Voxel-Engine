#include "world/ChunkPregenerator.hpp"
#include "core/LogManager.hpp"
#include <atomic>
#include <mutex>
#include <condition_variable>

namespace nve {

namespace world {

// 内部状态结构
struct ChunkPregenerator::InternalState {
    std::atomic<int> pendingTasks;
    std::mutex stateMutex;
    std::condition_variable completionCV;
    
    InternalState() : pendingTasks(0) {}
};

/**
 * @brief 区块预生成器构造函数
 * @param world 世界指针
 * @param taskSystem 任务系统指针
 */
ChunkPregenerator::ChunkPregenerator(World* world, TaskSystem* taskSystem) 
    : world(world), taskSystem(taskSystem),
      radius(0), currentRadius(0), currentX(0), currentZ(0),
      direction(0), steps(1), stepCount(0), running(false),
      state(new InternalState()) {
}

/**
 * @brief 析构函数
 */
ChunkPregenerator::~ChunkPregenerator() {
    if (running) {
        stop();
    }
}

/**
 * @brief 生成螺旋模式的区块位置队列
 * 从中心开始，按照螺旋方式向外扩展，生成区块位置
 */
void ChunkPregenerator::generateSpiralPattern() {
    // 螺旋方向：右、上、左、下
    const int dx[] = {1, 0, -1, 0};
    const int dz[] = {0, 1, 0, -1};
    
    for (int r = 0; r <= radius; ++r) {
        if (r == 0) {
            // 中心区块
            generationQueue.emplace(0, 0);
        } else {
            // 从 (r, -r) 开始
            int x = r;
            int z = -r;
            
            for (int dir = 0; dir < 4; ++dir) {
                int localSteps = 2 * r;
                for (int i = 0; i < localSteps; ++i) {
                    generationQueue.emplace(x, z);
                    x += dx[dir];
                    z += dz[dir];
                }
            }
        }
    }
}

/**
 * @brief 生成指定位置的区块（线程安全）
 * @param pos 区块位置
 */
void ChunkPregenerator::generateChunk(const ChunkPos& pos) {
    try {
        // 生成区块（完整实现）
        [[maybe_unused]] auto result = world->loadChunk(pos.x, pos.z);
        
        // 标记为已生成（线程安全）
        {
            std::lock_guard<std::mutex> lock(state->stateMutex);
            generatedChunks.insert(pos);
        }
        
        NVE_CORE_DEBUG("Generated chunk ({}, {})", pos.x, pos.z);
    } catch (const std::exception& e) {
        NVE_CORE_ERROR("Failed to generate chunk ({}, {}): {}", pos.x, pos.z, e.what());
    }
    
    // 递减待处理任务计数
    int remaining = --state->pendingTasks;
    if (remaining <= 0) {
        state->completionCV.notify_all();
    }
}

/**
 * @brief 开始区块预生成
 * @param radiusParam 预生成半径
 * @param center 预生成中心位置
 */
void ChunkPregenerator::start(int radiusParam, const glm::ivec2& center) {
    this->radius = radiusParam;
    currentX = center.x;
    currentZ = center.y;
    running = true;
    
    // 重置待处理任务计数
    state->pendingTasks = 0;
    
    // 清空队列和已生成集合
    while (!generationQueue.empty()) {
        generationQueue.pop();
    }
    generatedChunks.clear();
    
    // 生成螺旋模式
    generateSpiralPattern();
    
    // 初始化待处理任务数量
    {
        std::lock_guard<std::mutex> lock(state->stateMutex);
        size_t queueSize = generationQueue.size();
        state->pendingTasks = static_cast<int>(queueSize);
    }
    
    int totalChunks = (2 * radius + 1) * (2 * radius + 1);
    NVE_CORE_INFO("Started chunk pregeneration with radius {} (total {} chunks)", radiusParam, totalChunks);
}

/**
 * @brief 停止区块预生成
 */
void ChunkPregenerator::stop() {
    running = false;
    
    // 清空队列
    {
        std::lock_guard<std::mutex> lock(state->stateMutex);
        while (!generationQueue.empty()) {
            generationQueue.pop();
        }
        state->pendingTasks = 0;
    }
    
    // 通知等待线程
    state->completionCV.notify_all();
    
    NVE_CORE_INFO("Stopped chunk pregeneration, {} chunks generated", generatedChunks.size());
}

/**
 * @brief 检查预生成是否正在运行
 * @return 是否正在运行
 */
bool ChunkPregenerator::isRunning() const {
    return running;
}

/**
 * @brief 获取预生成进度
 * @return 已生成的区块数量
 */
int ChunkPregenerator::getProgress() const {
    return static_cast<int>(generatedChunks.size());
}

/**
 * @brief 获取总区块数量
 * @return 预生成区域的总区块数量
 */
int ChunkPregenerator::getTotalChunks() const {
    return (2 * radius + 1) * (2 * radius + 1);
}

/**
 * @brief 获取进度百分比
 * @return 进度百分比 (0.0 - 1.0)
 */
float ChunkPregenerator::getProgressPercent() const {
    int total = getTotalChunks();
    if (total == 0) return 0.0f;
    return static_cast<float>(getProgress()) / static_cast<float>(total);
}

/**
 * @brief 等待预生成完成
 * @param timeoutMs 超时毫秒数
 * @return 是否完成
 */
bool ChunkPregenerator::waitForCompletion(int timeoutMs) {
    std::unique_lock<std::mutex> lock(state->stateMutex);
    
    if (!running && generationQueue.empty() && state->pendingTasks <= 0) {
        return true;
    }
    
    if (timeoutMs <= 0) {
        // 无限等待
        state->completionCV.wait(lock, [this]() {
            return !running || (generationQueue.empty() && state->pendingTasks <= 0);
        });
    } else {
        // 超时等待
        if (!state->completionCV.wait_for(lock, std::chrono::milliseconds(timeoutMs), [this]() {
            return !running || (generationQueue.empty() && state->pendingTasks <= 0);
        })) {
            return false; // 超时
        }
    }
    
    return generationQueue.empty() && state->pendingTasks <= 0;
}

/**
 * @brief 更新预生成状态，处理区块生成任务（完整实现）
 */
void ChunkPregenerator::update() {
    if (!running) return;
    
    // 限制并发任务数
    // const int MAX_CONCURRENT_TASKS = 16; // 预留，暂未使用
    
    // 处理队列中的区块生成任务
    ChunkPos pos;
    bool hasTask = false;
    
    {
        std::lock_guard<std::mutex> lock(state->stateMutex);
        
        if (!generationQueue.empty() && state->pendingTasks > 0) {
            pos = generationQueue.front();
            generationQueue.pop();
            hasTask = true;
        }
    }
    
    if (hasTask) {
        // 转换为世界坐标
        ChunkPos worldPos(currentX + pos.x, currentZ + pos.z);
        
        // 检查是否已经生成
        {
            std::lock_guard<std::mutex> lock(state->stateMutex);
            if (generatedChunks.count(worldPos) > 0) {
                // 已经生成，递减计数
                int remaining = --state->pendingTasks;
                if (remaining <= 0) {
                    state->completionCV.notify_all();
                }
                return;
            }
        }
        
        // 提交生成任务
        taskSystem->submit([this, worldPos]() {
            generateChunk(worldPos);
        });
    }
    
    // 检查是否完成（完整实现）
    {
        std::lock_guard<std::mutex> lock(state->stateMutex);
        if (generationQueue.empty() && state->pendingTasks <= 0) {
            running = false;
            NVE_CORE_INFO("Chunk pregeneration completed! Generated {} chunks", generatedChunks.size());
            state->completionCV.notify_all();
        }
    }
}

} // namespace world
} // namespace nve