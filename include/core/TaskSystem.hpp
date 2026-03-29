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

class TaskSystem {
public:
    static TaskSystem& getInstance();

    TaskSystem(const TaskSystem&) = delete;
    TaskSystem& operator=(const TaskSystem&) = delete;

    void initialize(u32 threadCount = 0);
    void shutdown();

    template<typename F, typename... Args>
    auto submit(F&& func, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>> {
        using ReturnType = std::invoke_result_t<F, Args...>;
        
        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<F>(func), std::forward<Args>(args)...)
        );
        
        std::future<ReturnType> result = task->get_future();
        
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            m_tasks.emplace([task]() { (*task)(); });
        }
        
        m_queueCondition.notify_one();
        m_taskCount.fetch_add(1, std::memory_order_relaxed);
        
        return result;
    }

    void waitForAllTasks();

    bool isRunning() const { return m_running.load(std::memory_order_acquire); }
    u32 getTaskCount() const { return m_taskCount.load(std::memory_order_relaxed); }

private:
    TaskSystem() = default;
    ~TaskSystem() = default;

    void workerThread();

    std::vector<std::thread> m_workers;
    std::queue<std::function<void()>> m_tasks;
    std::mutex m_queueMutex;
    std::condition_variable m_queueCondition;
    std::condition_variable m_allTasksDoneCondition;
    std::mutex m_allTasksDoneMutex;
    std::atomic<bool> m_running;
    std::atomic<u32> m_taskCount;
};

} // namespace nve
