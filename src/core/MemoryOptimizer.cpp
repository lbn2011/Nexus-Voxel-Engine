#include "core/MemoryOptimizer.hpp"
#include "core/LogManager.hpp"
#include <glm/glm.hpp>

namespace nve {

MemoryOptimizer::MemoryOptimizer() {
    // 初始化内存池
}

MemoryOptimizer::~MemoryOptimizer() {
    clearAllPools();
}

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

template<typename T>
void MemoryOptimizer::deallocate(T* ptr) {
    // 简化实现，实际需要跟踪内存块和引用计数
    delete ptr;
}

size_t MemoryOptimizer::getPoolSize(const std::string& poolName) const {
    auto it = memoryPools.find(poolName);
    if (it != memoryPools.end()) {
        // 简化实现，实际需要返回正确的大小
        return 0;
    }
    return 0;
}

void MemoryOptimizer::clearPool(const std::string& poolName) {
    auto it = memoryPools.find(poolName);
    if (it != memoryPools.end()) {
        memoryPools.erase(it);
    }
}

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