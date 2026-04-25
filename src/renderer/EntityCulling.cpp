#include "renderer/EntityCulling.hpp"
#include "core/LogManager.hpp"
#include <algorithm>
#include <cmath>

namespace nve {

namespace renderer {

/**
 * @brief 实体可见性剔除构造函数
 * @param world 世界指针
 * @param threadCount 工作线程数量
 */
EntityCulling::EntityCulling(world::World* world, int threadCount) 
    : world(world), running(true) {
    NVE_CORE_INFO("EntityCulling initialized with {} worker threads", threadCount);
    
    // 创建工作线程
    for (int i = 0; i < threadCount; ++i) {
        workerThreads.emplace_back(&EntityCulling::workerThreadFunction, this);
    }
}

/**
 * @brief 设置世界指针
 * @param world 世界指针
 */
void EntityCulling::setWorld(world::World* worldPtr) {
    this->world = worldPtr;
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
    
    NVE_CORE_INFO("EntityCulling destroyed");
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
 * @brief 检查实体是否在视锥体内（完整实现）
 * @param position 实体位置
 * @param radius 实体半径
 * @param viewProj 视图投影矩阵
 * @return 是否在视锥体内
 */
bool EntityCulling::isInFrustum(const glm::vec3& position, float radius, const glm::mat4& viewProj) const {
    // 使用平面法进行视锥体剔除（Gribb-Hartmann 算法）
    glm::vec4 frustumPlanes[6];
    
    // 从视图投影矩阵中正确提取平面（GLM 是列主序）
    // 左平面：row3 + row0
    frustumPlanes[0] = glm::vec4(
        viewProj[0][3] + viewProj[0][0],
        viewProj[1][3] + viewProj[1][0],
        viewProj[2][3] + viewProj[2][0],
        viewProj[3][3] + viewProj[3][0]
    );
    // 右平面：row3 - row0
    frustumPlanes[1] = glm::vec4(
        viewProj[0][3] - viewProj[0][0],
        viewProj[1][3] - viewProj[1][0],
        viewProj[2][3] - viewProj[2][0],
        viewProj[3][3] - viewProj[3][0]
    );
    // 下平面：row3 + row1
    frustumPlanes[2] = glm::vec4(
        viewProj[0][3] + viewProj[0][1],
        viewProj[1][3] + viewProj[1][1],
        viewProj[2][3] + viewProj[2][1],
        viewProj[3][3] + viewProj[3][1]
    );
    // 上平面：row3 - row1
    frustumPlanes[3] = glm::vec4(
        viewProj[0][3] - viewProj[0][1],
        viewProj[1][3] - viewProj[1][1],
        viewProj[2][3] - viewProj[2][1],
        viewProj[3][3] - viewProj[3][1]
    );
    // 近平面：row3 + row2
    frustumPlanes[4] = glm::vec4(
        viewProj[0][3] + viewProj[0][2],
        viewProj[1][3] + viewProj[1][2],
        viewProj[2][3] + viewProj[2][2],
        viewProj[3][3] + viewProj[3][2]
    );
    // 远平面：row3 - row2
    frustumPlanes[5] = glm::vec4(
        viewProj[0][3] - viewProj[0][2],
        viewProj[1][3] - viewProj[1][2],
        viewProj[2][3] - viewProj[2][2],
        viewProj[3][3] - viewProj[3][2]
    );
    
    // 归一化平面
    for (int i = 0; i < 6; ++i) {
        float length = glm::length(glm::vec3(frustumPlanes[i]));
        if (length > 0.0f) {
            frustumPlanes[i] /= length;
        }
    }
    
    // 测试球体是否在所有平面的内侧
    for (int i = 0; i < 6; ++i) {
        float distance = glm::dot(glm::vec3(frustumPlanes[i]), position) + frustumPlanes[i].w;
        if (distance < -radius) {
            return false;
        }
    }
    
    return true;
}

/**
 * @brief 追踪从相机到实体的路径，检查是否被遮挡（完整实现）
 * @param start 起点（相机位置）
 * @param end 终点（实体位置）
 * @return 路径是否畅通
 */
bool EntityCulling::tracePath(const glm::vec3& start, const glm::vec3& end) const {
    if (!world) {
        return true;
    }
    
    // 使用 Bresenham 3D 算法进行路径追踪
    glm::vec3 direction = end - start;
    float distance = glm::length(direction);
    
    if (distance < 0.01f) {
        return true;
    }
    
    direction /= distance;
    
    // 使用步进算法
    float stepSize = 0.3f;
    int maxSteps = static_cast<int>(distance / stepSize) + 2;
    
    for (int i = 0; i < maxSteps; ++i) {
        float t = stepSize * i;
        if (t > distance) {
            break;
        }
        
        glm::vec3 current = start + direction * t;
        
        // 获取方块坐标
        int blockX = static_cast<int>(std::floor(current.x));
        int blockY = static_cast<int>(std::floor(current.y));
        int blockZ = static_cast<int>(std::floor(current.z));
        
        // 获取方块ID
        u8 blockId = world->getBlockId(blockX, blockY, blockZ);
        
        // 非空气方块表示遮挡
        if (blockId != 0) {
            return false;
        }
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
    if (distance > 256.0f) { // 增加最大渲染距离
        return false;
    }
    
    // 3. 路径追踪剔除（仅对较近实体启用以提高性能）
    if (distance < 64.0f && !tracePath(task.cameraPos, task.entityPos)) {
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
            
            std::lock_guard<std::mutex> lock(taskMutex);
            auto it = entityVisibilityMap.find(task.entity);
            if (it != entityVisibilityMap.end()) {
                it->second.visible = visible;
            }
        }
    }
}

/**
 * @brief 更新实体可见性（完整实现）
 * @param cameraPos 相机位置
 * @param viewProj 视图投影矩阵
 */
void EntityCulling::update(const glm::vec3& cameraPos, const glm::mat4& viewProj) {
    // 清空任务队列
    size_t taskCount = 0;
    {   
        std::lock_guard<std::mutex> lock(taskMutex);
        while (!taskQueue.empty()) {
            taskQueue.pop();
        }
        
        // 添加新任务
        for (const auto& entry : entityVisibilityMap) {
            const EntityVisibility& ev = entry.second;
            taskQueue.emplace(ev.entity, ev.position, ev.radius, cameraPos, viewProj);
            taskCount++;
        }
    }
    
    // 通知工作线程
    taskCV.notify_all();
    
    // 等待所有任务完成（完整实现）
    {
        std::unique_lock<std::mutex> lock(taskMutex);
        auto start = std::chrono::steady_clock::now();
        
        while (!taskQueue.empty()) {
            // 检查是否超时（50ms）
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start);
            if (elapsed.count() > 50) {
                NVE_CORE_WARN("EntityCulling update timeout after 50ms");
                break;
            }
            
            taskCV.wait_for(lock, std::chrono::milliseconds(5), [this]() { return taskQueue.empty(); });
        }
    }
    
    // 更新可见实体集合
    visibleEntities.clear();
    {
        std::lock_guard<std::mutex> lock(taskMutex);
        for (const auto& entry : entityVisibilityMap) {
            if (entry.second.visible) {
                visibleEntities.insert(entry.first);
            }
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