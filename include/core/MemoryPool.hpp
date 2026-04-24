#pragma once

#include "core/Types.hpp"
#include <vector>
#include <memory>
#include <mutex>
#include <queue>

namespace nve {

/**
 * @brief 内存池类，用于优化内存分配和减少内存碎片
 * @tparam T 内存池管理的对象类型
 */
template <typename T>
class MemoryPool {
public:
    /**
     * @brief 构造函数
     * @param blockSize 内存块大小
     * @param initialBlocks 初始内存块数量
     */
    MemoryPool(size_t blockSize = 1024, size_t initialBlocks = 1) : m_blockSize(blockSize) {
        for (size_t i = 0; i < initialBlocks; ++i) {
            allocateBlock();
        }
    }

    /**
     * @brief 析构函数
     */
    ~MemoryPool() {
        for (auto& block : m_blocks) {
            delete[] block;
        }
    }

    /**
     * @brief 分配对象
     * @return 分配的对象指针
     */
    T* allocate() {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (m_freeList.empty()) {
            allocateBlock();
        }

        T* ptr = m_freeList.front();
        m_freeList.pop();
        return ptr;
    }

    /**
     * @brief 释放对象
     * @param ptr 要释放的对象指针
     */
    void deallocate(T* ptr) {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (!ptr) {
            return;
        }

        // 调用析构函数
        ptr->~T();
        
        // 将对象添加到自由列表
        m_freeList.push(ptr);
    }

    /**
     * @brief 分配并构造对象
     * @tparam Args 构造函数参数类型
     * @param args 构造函数参数
     * @return 构造的对象指针
     */
    template <typename... Args>
    T* construct(Args&&... args) {
        T* ptr = allocate();
        // 原地构造对象
        new (ptr) T(std::forward<Args>(args)...);
        return ptr;
    }

    /**
     * @brief 销毁并释放对象
     * @param ptr 要销毁的对象指针
     */
    void destroy(T* ptr) {
        deallocate(ptr);
    }

private:
    /**
     * @brief 分配内存块
     */
    void allocateBlock() {
        T* block = new T[m_blockSize];
        m_blocks.push_back(block);

        // 将新分配的内存块中的对象添加到自由列表
        for (size_t i = 0; i < m_blockSize; ++i) {
            m_freeList.push(&block[i]);
        }
    }

    size_t m_blockSize; ///< 内存块大小
    std::vector<T*> m_blocks; ///< 内存块列表
    std::queue<T*> m_freeList; ///< 自由对象列表
    std::mutex m_mutex; ///< 互斥锁，用于线程安全
};

} // namespace nve
