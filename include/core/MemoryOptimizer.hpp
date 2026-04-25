#pragma once

#include "core/Types.hpp"
#include <unordered_map>
#include <vector>
#include <memory>
#include <string>
#include <type_traits>
#include <glm/glm.hpp>

namespace nve {

class MemoryOptimizer {
private:
    template<typename T>
    struct HashPool {
        std::unordered_map<T, T*> pool;
        std::vector<T*> allocated;
        
        ~HashPool() {
            for (T* ptr : allocated) {
                delete ptr;
            }
        }
        
        T* getOrCreate(const T& value) {
            auto it = pool.find(value);
            if (it != pool.end()) {
                return it->second;
            }
            T* newPtr = new T(value);
            pool[value] = newPtr;
            allocated.push_back(newPtr);
            return newPtr;
        }
    };
    
    HashPool<std::string> stringPool;
    HashPool<int> intPool;
    HashPool<float> floatPool;
    HashPool<bool> boolPool;
    
    template<typename T>
    struct MemoryPool {
        struct Block {
            T* data;
            size_t capacity;
            size_t used;
            
            Block(size_t cap) : capacity(cap), used(0) {
                data = new T[cap];
            }
            
            ~Block() {
                delete[] data;
            }
            
            bool hasSpace() const { return used < capacity; }
            T* allocate() {
                if (used < capacity) {
                    return &data[used++];
                }
                return nullptr;
            }
        };
        
        std::vector<std::unique_ptr<Block>> blocks;
        std::vector<T*> freeList;
        size_t blockSize;
        
        MemoryPool(size_t blockSize = 1024) : blockSize(blockSize) {
        }
        
        ~MemoryPool() = default;
        
        T* allocate() {
            if (!freeList.empty()) {
                T* ptr = freeList.back();
                freeList.pop_back();
                return ptr;
            }
            
            for (auto& block : blocks) {
                if (block->hasSpace()) {
                    return block->allocate();
                }
            }
            
            blocks.emplace_back(std::make_unique<Block>(blockSize));
            return blocks.back()->allocate();
        }
        
        void deallocate(T* ptr) {
            freeList.push_back(ptr);
        }
        
        size_t size() const {
            size_t total = 0;
            for (const auto& block : blocks) {
                total += block->used;
            }
            return total - freeList.size();
        }
        
        void clear() {
            freeList.clear();
            for (auto& block : blocks) {
                block->used = 0;
            }
        }
    };
    
    struct IPool {
        virtual ~IPool() = default;
        virtual size_t size() const = 0;
        virtual void clear() = 0;
    };
    
    template<typename T>
    struct PoolWrapper : IPool {
        std::unique_ptr<MemoryPool<T>> pool;
        
        PoolWrapper(size_t blockSize = 1024) : pool(std::make_unique<MemoryPool<T>>(blockSize)) {}
        
        size_t size() const override {
            return pool->size();
        }
        
        void clear() override {
            pool->clear();
        }
    };
    
    std::unordered_map<std::string, std::unique_ptr<IPool>> memoryPools;
    
public:
    MemoryOptimizer();
    ~MemoryOptimizer();
    // 显式初始化与关闭，避免在静态构造期间使用依赖于外部系统（如日志）
    void init();
    void shutdown();
    
    template<typename T>
    T* intern(const T& value);
    
    template<typename T>
    T* allocate();
    
    template<typename T>
    void deallocate(T* ptr);
    
    size_t getPoolSize(const std::string& poolName) const;
    void clearPool(const std::string& poolName);
    void clearAllPools();
};

// 自定义哈希函数模板
template<typename T>
struct FastHash {
    size_t operator()(const T& value) const {
        return std::hash<T>()(value);
    }
};

// 特化 std::string 的哈希函数
template<>
struct FastHash<std::string> {
    size_t operator()(const std::string& str) const {
        size_t hash = 0;
        for (char c : str) {
            hash = hash * 31 + static_cast<unsigned char>(c);
        }
        return hash;
    }
};

// 特化 glm::ivec3 的哈希函数（如果使用了 glm）
template<>
struct FastHash<glm::ivec3> {
    size_t operator()(const glm::ivec3& vec) const {
        size_t hash = 0;
        hash = hash * 31 + static_cast<size_t>(vec.x);
        hash = hash * 31 + static_cast<size_t>(vec.y);
        hash = hash * 31 + static_cast<size_t>(vec.z);
        return hash;
    }
};

// 单例模式
extern MemoryOptimizer g_memoryOptimizer;

} // namespace nve