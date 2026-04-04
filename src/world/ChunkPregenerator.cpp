#include "world/ChunkPregenerator.hpp"
#include "core/LogManager.hpp"

namespace nve {

namespace world {

/**
 * @brief 区块预生成器构造函数
 * @param world 世界指针
 * @param taskSystem 任务系统指针
 */
ChunkPregenerator::ChunkPregenerator(World* world, TaskSystem* taskSystem) 
    : world(world), taskSystem(taskSystem),
      radius(0), currentRadius(0), currentX(0), currentZ(0),
      direction(0), steps(1), stepCount(0), running(false) {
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
                int steps = 2 * r;
                for (int i = 0; i < steps; ++i) {
                    generationQueue.emplace(x, z);
                    x += dx[dir];
                    z += dz[dir];
                }
            }
        }
    }
}

/**
 * @brief 生成指定位置的区块
 * @param pos 区块位置
 */
void ChunkPregenerator::generateChunk(const ChunkPos& pos) {
    // 生成区块
    world->generateChunk(pos.x, pos.z);
    
    // 标记为已生成
    generatedChunks.insert(pos);
}

/**
 * @brief 开始区块预生成
 * @param radius 预生成半径
 * @param center 预生成中心位置
 */
void ChunkPregenerator::start(int radius, const glm::ivec2& center) {
    this->radius = radius;
    currentX = center.x;
    currentZ = center.y;
    running = true;
    
    // 清空队列和已生成集合
    while (!generationQueue.empty()) {
        generationQueue.pop();
    }
    generatedChunks.clear();
    
    // 生成螺旋模式
    generateSpiralPattern();
    
    LogManager::getCoreLogger()->info("Started chunk pregeneration with radius {}", radius);
}

/**
 * @brief 停止区块预生成
 */
void ChunkPregenerator::stop() {
    running = false;
    LogManager::getCoreLogger()->info("Stopped chunk pregeneration");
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
    return generatedChunks.size();
}

/**
 * @brief 获取总区块数量
 * @return 预生成区域的总区块数量
 */
int ChunkPregenerator::getTotalChunks() const {
    return (2 * radius + 1) * (2 * radius + 1);
}

/**
 * @brief 更新预生成状态，处理区块生成任务
 */
void ChunkPregenerator::update() {
    if (!running) return;
    
    // 处理队列中的区块生成任务
    while (!generationQueue.empty() && taskSystem->getPendingTasks() < 8) { // 限制并发任务数
        ChunkPos pos = generationQueue.front();
        generationQueue.pop();
        
        // 转换为世界坐标
        ChunkPos worldPos(currentX + pos.x, currentZ + pos.z);
        
        // 检查是否已经生成
        if (generatedChunks.count(worldPos) == 0) {
            // 提交生成任务
            taskSystem->submit([this, worldPos]() {
                generateChunk(worldPos);
            });
        }
    }
    
    // 检查是否完成
    if (generationQueue.empty() && taskSystem->getPendingTasks() == 0) {
        running = false;
        LogManager::getCoreLogger()->info("Chunk pregeneration completed");
    }
}

} // namespace world
} // namespace nve