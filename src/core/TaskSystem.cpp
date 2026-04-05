#include "core/TaskSystem.hpp"
#include "core/LogManager.hpp"
#include <unordered_map>

namespace nve {

/**
 * @brief 获取 TaskSystem 单例实例
 * @return TaskSystem 引用
 */
TaskSystem& TaskSystem::getInstance() {
    static TaskSystem instance;
    return instance;
}

/**
 * @brief 初始化任务系统
 * @param threadCount 线程数量
 */
void TaskSystem::initialize(u32 threadCount) {
    if (m_running.load(std::memory_order_acquire)) {
        NVE_CORE_WARN("TaskSystem already initialized!");
        return;
    }

    m_running.store(true, std::memory_order_release);
    m_taskCount.store(0, std::memory_order_relaxed);

    if (threadCount == 0) {
        threadCount = std::max(1u, std::thread::hardware_concurrency() - 1);
    }

    NVE_CORE_INFO("Initializing TaskSystem with {} worker threads", threadCount);

    m_workers.reserve(threadCount);
    for (u32 i = 0; i < threadCount; ++i) {
        m_workers.emplace_back(&TaskSystem::workerThread, this);
    }

    NVE_CORE_INFO("TaskSystem initialized successfully");
}

/**
 * @brief 关闭任务系统
 */
void TaskSystem::shutdown() {
    if (!m_running.load(std::memory_order_acquire)) {
        NVE_CORE_WARN("TaskSystem already shut down!");
        return;
    }

    NVE_CORE_INFO("Shutting down TaskSystem...");

    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_running.store(false, std::memory_order_release);
    }

    m_queueCondition.notify_all();

    for (auto& worker : m_workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    m_workers.clear();
    // 清空任务队列
    while (!m_tasks.empty()) {
        m_tasks.pop();
    }

    // 清空分组任务数量
    {
        std::lock_guard<std::mutex> lock(m_groupTaskCountsMutex);
        m_groupTaskCounts.clear();
    }

    NVE_CORE_INFO("TaskSystem shut down successfully");
}

/**
 * @brief 等待所有任务完成
 */
void TaskSystem::waitForAllTasks() {
    std::unique_lock<std::mutex> lock(m_allTasksDoneMutex);
    m_allTasksDoneCondition.wait(lock, [this]() {
        return m_taskCount.load(std::memory_order_relaxed) == 0;
    });
}

/**
 * @brief 等待指定分组的任务完成
 * @param group 任务分组
 */
void TaskSystem::waitForGroupTasks(const String& group) {
    while (true) {
        u32 count = getGroupTaskCount(group);
        if (count == 0) {
            break;
        }
        std::this_thread::yield();
    }
}

/**
 * @brief 获取指定分组的任务数量
 * @param group 任务分组
 * @return 任务数量
 */
u32 TaskSystem::getGroupTaskCount(const String& group) const {
    std::lock_guard<std::mutex> lock(m_groupTaskCountsMutex);
    auto it = m_groupTaskCounts.find(group);
    if (it != m_groupTaskCounts.end()) {
        return it->second.load(std::memory_order_relaxed);
    }
    return 0;
}

/**
 * @brief 工作线程函数
 */
void TaskSystem::workerThread() {
    while (true) {
        Task task;

        {
            std::unique_lock<std::mutex> lock(m_queueMutex);
            m_queueCondition.wait(lock, [this]() {
                return !m_running.load(std::memory_order_acquire) || !m_tasks.empty();
            });

            if (!m_running.load(std::memory_order_acquire) && m_tasks.empty()) {
                return;
            }

            task = std::move(const_cast<Task&>(m_tasks.top()));
            m_tasks.pop();
        }

        try {
            task.func();
        } catch (const std::exception& e) {
            NVE_CORE_ERROR("Task threw an exception: {}", e.what());
        }

        // 更新任务数量
        u32 remaining = m_taskCount.fetch_sub(1, std::memory_order_relaxed) - 1;
        if (remaining == 0) {
            m_allTasksDoneCondition.notify_all();
        }

        // 更新分组任务数量
        {
            std::lock_guard<std::mutex> lock(m_groupTaskCountsMutex);
            auto it = m_groupTaskCounts.find(task.group);
            if (it != m_groupTaskCounts.end()) {
                it->second.fetch_sub(1, std::memory_order_relaxed);
            }
        }
    }
}

} // namespace nve
