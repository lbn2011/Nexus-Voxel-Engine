#pragma once

#include "core/Types.hpp"
#include <unordered_map>
#include <vector>
#include <memory>
#include <typeindex>
#include <cassert>

namespace nve::ecs {

/**
 * @brief 组件池接口
 */
class IComponentPool {
public:
    virtual ~IComponentPool() = default;
    /**
     * @brief 移除实体的组件
     * @param entity 实体
     */
    virtual void remove(Entity entity) = 0;
    /**
     * @brief 清空组件池
     */
    virtual void clear() = 0;
};

/**
 * @brief 组件池类，用于存储和管理组件
 * @tparam T 组件类型
 */
template<typename T>
class ComponentPool : public IComponentPool {
public:
    /**
     * @brief 构造函数
     */
    ComponentPool() = default;

    /**
     * @brief 添加组件
     * @param entity 实体
     * @param component 组件
     * @return 组件引用
     */
    T& add(Entity entity, T component) {
        assert(m_entityToIndex.find(entity) == m_entityToIndex.end() && "Component already exists for entity!");
        
        u32 index = static_cast<u32>(m_components.size());
        m_entityToIndex[entity] = index;
        m_indexToEntity[index] = entity;
        m_components.push_back(std::move(component));
        
        return m_components.back();
    }

    /**
     * @brief 移除组件
     * @param entity 实体
     */
    void remove(Entity entity) override {
        auto it = m_entityToIndex.find(entity);
        if (it == m_entityToIndex.end()) return;

        u32 removedIndex = it->second;
        u32 lastIndex = static_cast<u32>(m_components.size()) - 1;
        Entity lastEntity = m_indexToEntity[lastIndex];

        if (removedIndex != lastIndex) {
            m_components[removedIndex] = std::move(m_components[lastIndex]);
            m_entityToIndex[lastEntity] = removedIndex;
            m_indexToEntity[removedIndex] = lastEntity;
        }

        m_components.pop_back();
        m_entityToIndex.erase(entity);
        m_indexToEntity.erase(lastIndex);
    }

    /**
     * @brief 获取组件
     * @param entity 实体
     * @return 组件指针，若不存在则返回 nullptr
     */
    T* get(Entity entity) {
        auto it = m_entityToIndex.find(entity);
        if (it == m_entityToIndex.end()) return nullptr;
        return &m_components[it->second];
    }

    /**
     * @brief 获取组件（常量版本）
     * @param entity 实体
     * @return 常量组件指针，若不存在则返回 nullptr
     */
    const T* get(Entity entity) const {
        auto it = m_entityToIndex.find(entity);
        if (it == m_entityToIndex.end()) return nullptr;
        return &m_components[it->second];
    }

    /**
     * @brief 检查实体是否有组件
     * @param entity 实体
     * @return 是否有组件
     */
    bool has(Entity entity) const {
        return m_entityToIndex.contains(entity);
    }

    /**
     * @brief 清空组件池
     */
    void clear() override {
        m_components.clear();
        m_entityToIndex.clear();
        m_indexToEntity.clear();
    }

    /**
     * @brief 获取组件数量
     * @return 组件数量
     */
    [[nodiscard]] usize size() const { return m_components.size(); }

private:
    std::vector<T> m_components;                     ///< 组件列表
    std::unordered_map<Entity, u32> m_entityToIndex; ///< 实体到索引的映射
    std::unordered_map<u32, Entity> m_indexToEntity; ///< 索引到实体的映射
};

/**
 * @brief 组件管理器类，用于管理组件池
 */
class ComponentManager {
public:
    /**
     * @brief 构造函数
     */
    ComponentManager() = default;
    /**
     * @brief 析构函数
     */
    ~ComponentManager() = default;

    /**
     * @brief 注册组件类型
     * @tparam T 组件类型
     */
    template<typename T>
    void registerComponent() {
        std::type_index type = typeid(T);
        assert(!m_componentPools.contains(type) && "Component already registered!");
        m_componentPools[type] = std::make_unique<ComponentPool<T>>();
    }

    /**
     * @brief 添加组件
     * @tparam T 组件类型
     * @param entity 实体
     * @param component 组件
     * @return 组件引用
     */
    template<typename T>
    T& addComponent(Entity entity, T component) {
        return getPool<T>()->add(entity, std::move(component));
    }

    /**
     * @brief 移除组件
     * @tparam T 组件类型
     * @param entity 实体
     */
    template<typename T>
    void removeComponent(Entity entity) {
        getPool<T>()->remove(entity);
    }

    /**
     * @brief 获取组件
     * @tparam T 组件类型
     * @param entity 实体
     * @return 组件指针，若不存在则返回 nullptr
     */
    template<typename T>
    T* getComponent(Entity entity) {
        return getPool<T>()->get(entity);
    }

    /**
     * @brief 获取组件（常量版本）
     * @tparam T 组件类型
     * @param entity 实体
     * @return 常量组件指针，若不存在则返回 nullptr
     */
    template<typename T>
    const T* getComponent(Entity entity) const {
        return getPool<T>()->get(entity);
    }

    /**
     * @brief 检查实体是否有组件
     * @tparam T 组件类型
     * @param entity 实体
     * @return 是否有组件
     */
    template<typename T>
    bool hasComponent(Entity entity) const {
        return getPool<T>()->has(entity);
    }

    /**
     * @brief 实体被销毁时的处理
     * @param entity 实体
     */
    void entityDestroyed(Entity entity) {
        for (auto& [type, pool] : m_componentPools) {
            pool->remove(entity);
        }
    }

    /**
     * @brief 清空所有组件
     */
    void clear() {
        for (auto& [type, pool] : m_componentPools) {
            pool->clear();
        }
    }

private:
    /**
     * @brief 获取组件池
     * @tparam T 组件类型
     * @return 组件池
     */
    template<typename T>
    ComponentPool<T>* getPool() {
        std::type_index type = typeid(T);
        assert(m_componentPools.contains(type) && "Component not registered!");
        return static_cast<ComponentPool<T>*>(m_componentPools[type].get());
    }

    /**
     * @brief 获取组件池（常量版本）
     * @tparam T 组件类型
     * @return 常量组件池
     */
    template<typename T>
    const ComponentPool<T>* getPool() const {
        std::type_index type = typeid(T);
        assert(m_componentPools.contains(type) && "Component not registered!");
        return static_cast<const ComponentPool<T>*>(m_componentPools.at(type).get());
    }

    std::unordered_map<std::type_index, std::unique_ptr<IComponentPool>> m_componentPools; ///< 组件池映射
};

} // namespace nve::ecs
