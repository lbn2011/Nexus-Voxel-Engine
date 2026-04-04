#include "core/MemoryOptimizer.hpp"
#include "core/LogManager.hpp"
#include <glm/glm.hpp>

namespace nve {

/**
 * @brief 内存优化器构造函数
 */
MemoryOptimizer::MemoryOptimizer() {
    // 初始化内存池
}

/**
 * @brief 内存优化器析构函数
 */
MemoryOptimizer::~MemoryOptimizer() {
    clearAllPools();
}

/**
 * @brief 内部化对象，实现对象去重
 * @tparam T 对象类型
 * @param value 要内部化的对象
 * @return 内部化后的对象指针
 */
template<typename T>
T* MemoryOptimizer::intern(const T& value) {
    // 针对不同类型使用不同的哈希池
    if constexpr (std::is_same_v<T, std::string>) {
        return stringPool.getOrCreate(value);
    } else if constexpr (std::is_same_v<T, int>) {
        return intPool.getOrCreate(value);
    } else if constexpr (std::is_same_v<T, float>) {
        return floatPool.getOrCreate(value);
    } else if constexpr (std::is_same_v<T, bool>) {
        return boolPool.getOrCreate(value);
    } else {
        // 对于其他类型，直接返回新对象
        return new T(value);
    }
}

/**
 * @brief 从内存池分配对象
 * @tparam T 对象类型
 * @return 分配的对象指针
 */
template<typename T>
T* MemoryOptimizer::allocate() {
    std::string poolName = typeid(T).name();
    auto it = memoryPools.find(poolName);
    
    if (it == memoryPools.end()) {
        auto pool = std::make_unique<MemoryPool<T>>();
        memoryPools[poolName] = std::move(pool);
    }
    
    MemoryPool<T>* pool = static_cast<MemoryPool<T>*>(memoryPools[poolName].get());
    return pool->allocate();
}

/**
 * @brief 释放对象
 * @tparam T 对象类型
 * @param ptr 要释放的对象指针
 */
template<typename T>
void MemoryOptimizer::deallocate(T* ptr) {
    // 简化实现，实际需要跟踪内存块和引用计数
    delete ptr;
}

/**
 * @brief 获取内存池大小
 * @param poolName 内存池名称
 * @return 内存池大小
 */
size_t MemoryOptimizer::getPoolSize(const std::string& poolName) const {
    auto it = memoryPools.find(poolName);
    if (it != memoryPools.end()) {
        // 简化实现，实际需要返回正确的大小
        return 0;
    }
    return 0;
}

/**
 * @brief 清空指定内存池
 * @param poolName 内存池名称
 */
void MemoryOptimizer::clearPool(const std::string& poolName) {
    auto it = memoryPools.find(poolName);
    if (it != memoryPools.end()) {
        memoryPools.erase(it);
    }
}

/**
 * @brief 清空所有内存池
 */
void MemoryOptimizer::clearAllPools() {
    memoryPools.clear();
}

// 显式实例化常用类型
template std::string* MemoryOptimizer::intern(const std::string&);
template int* MemoryOptimizer::intern(const int&);
template float* MemoryOptimizer::intern(const float&);
template bool* MemoryOptimizer::intern(const bool&);

template std::string* MemoryOptimizer::allocate();
template int* MemoryOptimizer::allocate();
template float* MemoryOptimizer::allocate();
template bool* MemoryOptimizer::allocate();

template void MemoryOptimizer::deallocate(std::string*);
template void MemoryOptimizer::deallocate(int*);
template void MemoryOptimizer::deallocate(float*);
template void MemoryOptimizer::deallocate(bool*);

// 单例实例
MemoryOptimizer g_memoryOptimizer;

} // namespace nve