#pragma once

#include "core/Types.hpp"
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <future>
#include <functional>
#include <vector>

namespace nve {

/**
 * @brief 任务优先级枚举
 */
enum class TaskPriority {
    Low = 0,    ///< 低优先级
    Normal = 1, ///< 正常优先级
    High = 2    ///< 高优先级
};

/**
 * @brief 任务结构
 */
struct Task {
    std::function<void()> func;      ///< 任务函数
    TaskPriority priority;           ///< 任务优先级
    String group;                    ///< 任务分组

    /**
     * @brief 默认构造函数
     */
    Task() : priority(TaskPriority::Normal), group("default") {}

    /**
     * @brief 构造函数
     * @param f 任务函数
     * @param p 任务优先级
     * @param g 任务分组
     */
    Task(std::function<void()> f, TaskPriority p = TaskPriority::Normal, String g = "default")
        : func(std::move(f)), priority(p), group(std::move(g)) {}

    /**
     * @brief 比较运算符，用于优先级队列
     * @param other 另一个任务
     * @return 是否应该排在后面
     */
    bool operator<(const Task& other) const {
        // 优先级高的任务应该排在前面，所以使用相反的比较
        return static_cast<int>(priority) < static_cast<int>(other.priority);
    }
};

/**
 * @brief 任务系统类，用于管理并发任务
 */
class TaskSystem {
public:
    /**
     * @brief 获取单例实例
     * @return 任务系统实例
     */
    static TaskSystem& getInstance();

    TaskSystem(const TaskSystem&) = delete;
    TaskSystem& operator=(const TaskSystem&) = delete;

    /**
     * @brief 初始化任务系统
     * @param threadCount 线程数量，0 表示自动设置
     */
    void initialize(u32 threadCount = 0);
    /**
     * @brief 关闭任务系统
     */
    void shutdown();

    /**
     * @brief 提交任务
     * @tparam F 函数类型
     * @tparam Args 参数类型
     * @param func 函数
     * @param args 参数
     * @param priority 任务优先级
     * @param group 任务分组
     * @return 任务结果的 future
     */
    template<typename F, typename... Args>
    auto submit(F&& func, Args&&... args, TaskPriority priority = TaskPriority::Normal, const String& group = "default") -> std::future<std::invoke_result_t<F, Args...>> {
        using ReturnType = std::invoke_result_t<F, Args...>;
        
        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<F>(func), std::forward<Args>(args)...)
        );
        
        std::future<ReturnType> result = task->get_future();
        
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            m_tasks.emplace(
                [task]() { (*task)(); },
                priority,
                group
            );
        }
        
        // 更新分组任务数量
        {
            std::lock_guard<std::mutex> lock(m_groupTaskCountsMutex);
            m_groupTaskCounts[group].fetch_add(1, std::memory_order_relaxed);
        }
        
        m_queueCondition.notify_one();
        m_taskCount.fetch_add(1, std::memory_order_relaxed);
        
        return result;
    }

    /**
     * @brief 等待所有任务完成
     */
    void waitForAllTasks();

    /**
     * @brief 等待指定分组的任务完成
     * @param group 任务分组
     */
    void waitForGroupTasks(const String& group);

    /**
     * @brief 检查任务系统是否运行
     * @return 是否运行
     */
    bool isRunning() const { return m_running.load(std::memory_order_acquire); }
    /**
     * @brief 获取任务数量
     * @return 任务数量
     */
    u32 getTaskCount() const { return m_taskCount.load(std::memory_order_relaxed); }
    /**
     * @brief 获取指定分组的任务数量
     * @param group 任务分组
     * @return 任务数量
     */
    u32 getGroupTaskCount(const String& group) const;

private:
    /**
     * @brief 构造函数
     */
    TaskSystem() = default;
    /**
     * @brief 析构函数
     */
    ~TaskSystem() = default;

    /**
     * @brief 工作线程函数
     */
    void workerThread();

    std::vector<std::thread> m_workers;                 ///< 工作线程
    std::priority_queue<Task> m_tasks;                 ///< 任务队列（优先级队列）
    std::mutex m_queueMutex;                            ///< 队列互斥锁
    std::condition_variable m_queueCondition;           ///< 队列条件变量
    std::condition_variable m_allTasksDoneCondition;    ///< 所有任务完成条件变量
    std::mutex m_allTasksDoneMutex;                     ///< 所有任务完成互斥锁
    std::atomic<bool> m_running;                        ///< 是否运行
    std::atomic<u32> m_taskCount;                      ///< 任务数量
    std::unordered_map<String, std::atomic<u32>> m_groupTaskCounts; ///< 分组任务数量
    mutable std::mutex m_groupTaskCountsMutex;          ///< 分组任务数量互斥锁
};

} // namespace nve
