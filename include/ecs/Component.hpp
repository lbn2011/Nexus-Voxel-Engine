#pragma once

#include "core/Types.hpp"
#include <unordered_map>
#include <vector>
#include <memory>
#include <typeindex>
#include <cassert>

namespace nve::ecs {

class IComponentPool {
public:
    virtual ~IComponentPool() = default;
    virtual void remove(Entity entity) = 0;
    virtual void clear() = 0;
};

template<typename T>
class ComponentPool : public IComponentPool {
public:
    ComponentPool() = default;

    T& add(Entity entity, T component) {
        assert(m_entityToIndex.find(entity) == m_entityToIndex.end() && "Component already exists for entity!");
        
        u32 index = static_cast<u32>(m_components.size());
        m_entityToIndex[entity] = index;
        m_indexToEntity[index] = entity;
        m_components.push_back(std::move(component));
        
        return m_components.back();
    }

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

    T* get(Entity entity) {
        auto it = m_entityToIndex.find(entity);
        if (it == m_entityToIndex.end()) return nullptr;
        return &m_components[it->second];
    }

    const T* get(Entity entity) const {
        auto it = m_entityToIndex.find(entity);
        if (it == m_entityToIndex.end()) return nullptr;
        return &m_components[it->second];
    }

    bool has(Entity entity) const {
        return m_entityToIndex.contains(entity);
    }

    void clear() override {
        m_components.clear();
        m_entityToIndex.clear();
        m_indexToEntity.clear();
    }

    [[nodiscard]] usize size() const { return m_components.size(); }

private:
    std::vector<T> m_components;
    std::unordered_map<Entity, u32> m_entityToIndex;
    std::unordered_map<u32, Entity> m_indexToEntity;
};

class ComponentManager {
public:
    ComponentManager() = default;
    ~ComponentManager() = default;

    template<typename T>
    void registerComponent() {
        std::type_index type = typeid(T);
        assert(!m_componentPools.contains(type) && "Component already registered!");
        m_componentPools[type] = std::make_unique<ComponentPool<T>>();
    }

    template<typename T>
    T& addComponent(Entity entity, T component) {
        return getPool<T>()->add(entity, std::move(component));
    }

    template<typename T>
    void removeComponent(Entity entity) {
        getPool<T>()->remove(entity);
    }

    template<typename T>
    T* getComponent(Entity entity) {
        return getPool<T>()->get(entity);
    }

    template<typename T>
    const T* getComponent(Entity entity) const {
        return getPool<T>()->get(entity);
    }

    template<typename T>
    bool hasComponent(Entity entity) const {
        return getPool<T>()->has(entity);
    }

    void entityDestroyed(Entity entity) {
        for (auto& [type, pool] : m_componentPools) {
            pool->remove(entity);
        }
    }

    void clear() {
        for (auto& [type, pool] : m_componentPools) {
            pool->clear();
        }
    }

private:
    template<typename T>
    ComponentPool<T>* getPool() {
        std::type_index type = typeid(T);
        assert(m_componentPools.contains(type) && "Component not registered!");
        return static_cast<ComponentPool<T>*>(m_componentPools[type].get());
    }

    template<typename T>
    const ComponentPool<T>* getPool() const {
        std::type_index type = typeid(T);
        assert(m_componentPools.contains(type) && "Component not registered!");
        return static_cast<const ComponentPool<T>*>(m_componentPools.at(type).get());
    }

    std::unordered_map<std::type_index, std::unique_ptr<IComponentPool>> m_componentPools;
};

} // namespace nve::ecs
