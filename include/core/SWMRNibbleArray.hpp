#pragma once

#include "core/Types.hpp"
#include <atomic>
#include <vector>
#include <thread>
#include <deque>
#include <mutex>

namespace nve {

/**
 * @brief 单写多读半字节数组类，用于存储光照数据
 */
class SWMRNibbleArray {
private:
    static constexpr int INIT_STATE_NULL = 0;    ///< 空状态
    static constexpr int INIT_STATE_UNINIT = 1;  ///< 未初始化状态
    static constexpr int INIT_STATE_INIT = 2;    ///< 已初始化状态
    static constexpr int INIT_STATE_HIDDEN = 3;  ///< 隐藏状态
    
    static constexpr int ARRAY_SIZE = 16 * 16 * 16 / (8 / 4); // 4096 blocks / 2 = 2048 bytes
    
    static thread_local std::deque<u8*> WORKING_BYTES_POOL; ///< 线程本地工作字节池
    
    /**
     * @brief 分配字节
     * @return 分配的字节指针
     */
    static u8* allocateBytes();
    /**
     * @brief 释放字节
     * @param bytes 字节指针
     */
    static void freeBytes(u8* bytes);
    
    /**
     * @brief 检查数据是否全为零
     * @param data 数据指针
     * @return 是否全为零
     */
    static bool isAllZero(const u8* data);
    
    // Updating state (single writer)
    int stateUpdating = INIT_STATE_NULL; ///< 更新状态
    u8* storageUpdating = nullptr;     ///< 更新存储
    bool updatingDirty = false;          ///< 更新是否脏
    
    // Visible state (multiple readers)
    std::atomic<int> stateVisible{INIT_STATE_NULL}; ///< 可见状态
    std::atomic<u8*> storageVisible{nullptr};     ///< 可见存储
    
    // Mutex for synchronization
    std::mutex updateMutex; ///< 更新互斥锁
    
public:
    /**
     * @brief 构造函数
     */
    SWMRNibbleArray() = default;
    /**
     * @brief 析构函数
     */
    ~SWMRNibbleArray();
    
    /**
     * @brief 获取可见值
     * @param index 索引
     * @return 值
     */
    int getVisible(int index) const;
    /**
     * @brief 设置值
     * @param index 索引
     * @param value 值
     */
    void set(int index, int value);
    /**
     * @brief 更新可见状态
     * @return 是否更新成功
     */
    bool updateVisible();
    /**
     * @brief 检查是否脏
     * @return 是否脏
     */
    bool isDirty() const { return updatingDirty; }
    
    /**
     * @brief 设置隐藏状态
     * @param hidden 是否隐藏
     */
    void setHidden(bool hidden);
    /**
     * @brief 检查是否隐藏
     * @return 是否隐藏
     */
    bool isHidden() const { return stateVisible == INIT_STATE_HIDDEN; }
    
    /**
     * @brief 交换更新状态并标记为脏
     */
    void swapUpdatingAndMarkDirty();
    
    /**
     * @brief 获取数组大小
     * @return 数组大小
     */
    static constexpr int getArraySize() { return ARRAY_SIZE; }
};

} // namespace nve