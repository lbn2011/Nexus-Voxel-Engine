#include "renderer/EntityCulling.hpp"
#include "core/LogManager.hpp"

namespace nve {

namespace renderer {

/**
 * @brief 实体可见性剔除构造函数
 * @param world 世界指针
 * @param threadCount 工作线程数量
 */
EntityCulling::EntityCulling(const world::World* world, int threadCount) 
    : world(world), running(true) {
    // 创建工作线程
    for (int i = 0; i < threadCount; ++i) {
        workerThreads.emplace_back(&EntityCulling::workerThreadFunction, this);
    }
}

/**
 * @brief 实体可见性剔除析构函数
 * 停止工作线程并等待它们结束
 */
EntityCulling::~EntityCulling() {
    running = false;
    taskCV.notify_all();
    
    for (auto& thread : workerThreads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

/**
 * @brief 添加实体到可见性剔除系统
 * @param entity 实体ID
 * @param position 实体位置
 * @param radius 实体碰撞半径
 */
void EntityCulling::addEntity(ecs::Entity entity, const glm::vec3& position, float radius) {
    entityVisibilityMap.emplace(entity, EntityVisibility(entity, position, radius));
}

/**
 * @brief 从可见性剔除系统中移除实体
 * @param entity 实体ID
 */
void EntityCulling::removeEntity(ecs::Entity entity) {
    entityVisibilityMap.erase(entity);
    visibleEntities.erase(entity);
}

/**
 * @brief 更新实体的位置和半径
 * @param entity 实体ID
 * @param position 新位置
 * @param radius 新半径
 */
void EntityCulling::updateEntity(ecs::Entity entity, const glm::vec3& position, float radius) {
    auto it = entityVisibilityMap.find(entity);
    if (it != entityVisibilityMap.end()) {
        it->second.position = position;
        it->second.radius = radius;
    }
}

/**
 * @brief 检查实体是否在视锥体内
 * @param position 实体位置
 * @param radius 实体半径
 * @param viewProj 视图投影矩阵
 * @return 是否在视锥体内
 */
bool EntityCulling::isInFrustum(const glm::vec3& position, float radius, const glm::mat4& viewProj) const {
    // 简化的视锥体剔除
    glm::vec4 clipPos = viewProj * glm::vec4(position, 1.0f);
    if (clipPos.w <= 0) {
        return false;
    }
    
    glm::vec3 ndcPos = glm::vec3(clipPos) / clipPos.w;
    return ndcPos.x >= -1.0f - radius && ndcPos.x <= 1.0f + radius &&
           ndcPos.y >= -1.0f - radius && ndcPos.y <= 1.0f + radius &&
           ndcPos.z >= 0.0f - radius && ndcPos.z <= 1.0f + radius;
}

/**
 * @brief 追踪从相机到实体的路径，检查是否被遮挡
 * @param start 起点（相机位置）
 * @param end 终点（实体位置）
 * @return 路径是否畅通
 */
bool EntityCulling::tracePath(const glm::vec3& start, const glm::vec3& end) const {
    // 简化的路径追踪
    glm::vec3 direction = glm::normalize(end - start);
    float distance = glm::distance(start, end);
    float stepSize = 0.5f;
    
    for (float t = 0; t < distance; t += stepSize) {
        glm::vec3 current = start + direction * t;
        
        // 检查当前位置是否有方块
        int blockX = static_cast<int>(std::floor(current.x));
        int blockY = static_cast<int>(std::floor(current.y));
        int blockZ = static_cast<int>(std::floor(current.z));
        
        // 简化实现，实际需要从世界中获取方块
        // if (world->getBlockId(blockX, blockY, blockZ) != 0) {
        //     return false;
        // }
    }
    
    return true;
}

/**
 * @brief 检查实体是否可见
 * @param task 可见性任务
 * @return 实体是否可见
 */
bool EntityCulling::isEntityVisible(const VisibilityTask& task) {
    // 1. 视锥体剔除
    if (!isInFrustum(task.entityPos, task.entityRadius, task.viewProj)) {
        return false;
    }
    
    // 2. 距离剔除
    float distance = glm::distance(task.cameraPos, task.entityPos);
    if (distance > 128.0f) { // 最大渲染距离
        return false;
    }
    
    // 3. 路径追踪剔除
    if (!tracePath(task.cameraPos, task.entityPos)) {
        return false;
    }
    
    return true;
}

/**
 * @brief 工作线程函数，处理可见性任务
 */
void EntityCulling::workerThreadFunction() {
    while (running) {
        VisibilityTask task(0, glm::vec3(0), 0, glm::vec3(0), glm::mat4(1));
        bool hasTask = false;
        
        {   
            std::unique_lock<std::mutex> lock(taskMutex);
            taskCV.wait(lock, [this]() { return !taskQueue.empty() || !running; });
            
            if (!running) break;
            
            if (!taskQueue.empty()) {
                task = taskQueue.front();
                taskQueue.pop();
                hasTask = true;
            }
        }
        
        if (hasTask) {
            bool visible = isEntityVisible(task);
            
            auto it = entityVisibilityMap.find(task.entity);
            if (it != entityVisibilityMap.end()) {
                it->second.visible = visible;
            }
        }
    }
}

/**
 * @brief 更新实体可见性
 * @param cameraPos 相机位置
 * @param viewProj 视图投影矩阵
 */
void EntityCulling::update(const glm::vec3& cameraPos, const glm::mat4& viewProj) {
    // 清空任务队列
    {   
        std::lock_guard<std::mutex> lock(taskMutex);
        while (!taskQueue.empty()) {
            taskQueue.pop();
        }
    }
    
    // 添加新任务
    for (const auto& entry : entityVisibilityMap) {
        const EntityVisibility& ev = entry.second;
        taskQueue.emplace(ev.entity, ev.position, ev.radius, cameraPos, viewProj);
    }
    
    // 通知工作线程
    taskCV.notify_all();
    
    // 等待所有任务完成（简化实现）
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    
    // 更新可见实体集合
    visibleEntities.clear();
    for (const auto& entry : entityVisibilityMap) {
        if (entry.second.visible) {
            visibleEntities.insert(entry.first);
        }
    }
}

/**
 * @brief 获取可见实体集合
 * @return 可见实体的引用
 */
const std::unordered_set<ecs::Entity>& EntityCulling::getVisibleEntities() const {
    return visibleEntities;
}

/**
 * @brief 检查单个实体是否可见
 * @param entity 实体ID
 * @return 是否可见
 */
bool EntityCulling::isVisible(ecs::Entity entity) const {
    auto it = entityVisibilityMap.find(entity);
    return it != entityVisibilityMap.end() && it->second.visible;
}

/**
 * @brief 清空所有实体和任务
 */
void EntityCulling::clear() {
    entityVisibilityMap.clear();
    visibleEntities.clear();
    
    {   
        std::lock_guard<std::mutex> lock(taskMutex);
        while (!taskQueue.empty()) {
            taskQueue.pop();
        }
    }
}

} // namespace renderer
} // namespace nve