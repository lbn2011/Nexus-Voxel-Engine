#include "core/MemoryOptimizer.hpp"
#include "core/LogManager.hpp"
#include <glm/glm.hpp>
#include <typeinfo>

namespace nve {

/**
 * @brief 内存优化器构造函数
 */
MemoryOptimizer::MemoryOptimizer() {
    // 不在构造函数中记录日志，避免在静态初始化期间访问未初始化的日志系统
}

/**
 * @brief 内存优化器析构函数
 */
MemoryOptimizer::~MemoryOptimizer() {
    clearAllPools();
    // 析构时也不要直接记录日志，日志系统可能已被提前关闭
}

void MemoryOptimizer::init() {
    NVE_CORE_INFO("MemoryOptimizer initialized");
}

void MemoryOptimizer::shutdown() {
    NVE_CORE_INFO("MemoryOptimizer destroyed");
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
        // 对于其他类型，使用内存池
        T* ptr = allocate<T>();
        *ptr = value;
        return ptr;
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
        auto wrapper = std::make_unique<PoolWrapper<T>>();
        PoolWrapper<T>* wrapperPtr = wrapper.get();
        memoryPools[poolName] = std::move(wrapper);
        return wrapperPtr->pool->allocate();
    }
    
    PoolWrapper<T>* wrapper = static_cast<PoolWrapper<T>*>(it->second.get());
    return wrapper->pool->allocate();
}

/**
 * @brief 释放对象
 * @tparam T 对象类型
 * @param ptr 要释放的对象指针
 */
template<typename T>
void MemoryOptimizer::deallocate(T* ptr) {
    if (!ptr) return;
    
    std::string poolName = typeid(T).name();
    auto it = memoryPools.find(poolName);
    
    if (it != memoryPools.end()) {
        PoolWrapper<T>* wrapper = static_cast<PoolWrapper<T>*>(it->second.get());
        wrapper->pool->deallocate(ptr);
    } else {
        delete ptr;
    }
}

/**
 * @brief 获取内存池大小
 * @param poolName 内存池名称
 * @return 内存池大小
 */
size_t MemoryOptimizer::getPoolSize(const std::string& poolName) const {
    auto it = memoryPools.find(poolName);
    if (it != memoryPools.end()) {
        return it->second->size();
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
        it->second->clear();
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