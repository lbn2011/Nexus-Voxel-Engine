#pragma once

#include "ecs\Entity.hpp"
#include "ecs\Component.hpp"
#include "core\LogManager.hpp"
#include <vector>
#include <functional>
#include <unordered_set>

namespace nve::ecs {

/**
 * @brief 系统接口
 */
class ISystem {
public:
    virtual ~ISystem() = default;
    /**
     * @brief 更新系统
     * @param deltaTime 时间增量
     * @param entityManager 实体管理器
     * @param componentManager 组件管理器
     */
    virtual void update(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) = 0;
};

/**
 * @brief 系统基类
 * @tparam Components 组件类型
 */
template<typename... Components>
class System : public ISystem {
public:
    /**
     * @brief 构造函数
     */
    System() = default;
    /**
     * @brief 析构函数
     */
    ~System() override = default;

    /**
     * @brief 更新系统
     * @param deltaTime 时间增量
     * @param entityManager 实体管理器
     * @param componentManager 组件管理器
     */
    void update(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) override {
        updateImpl(deltaTime, entityManager, componentManager);
    }

protected:
    /**
     * @brief 更新实现
     * @param deltaTime 时间增量
     * @param entityManager 实体管理器
     * @param componentManager 组件管理器
     */
    virtual void updateImpl(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) = 0;
};

/**
 * @brief 系统管理器类，用于管理系统
 */
class SystemManager {
public:
    /**
     * @brief 构造函数
     */
    SystemManager() = default;
    /**
     * @brief 析构函数
     */
    ~SystemManager() = default;

    /**
     * @brief 注册系统
     * @tparam T 系统类型
     * @tparam Args 构造参数类型
     * @param args 构造参数
     */
    template<typename T, typename... Args>
    void registerSystem(Args&&... args) {
        std::type_index type = typeid(T);
        assert(!m_systems.contains(type) && "System already registered!");
        m_systems[type] = std::make_unique<T>(std::forward<Args>(args)...);
        m_systemOrder.push_back(type);
    }

    /**
     * @brief 获取系统
     * @tparam T 系统类型
     * @return 系统指针，若不存在则返回 nullptr
     */
    template<typename T>
    T* getSystem() {
        std::type_index type = typeid(T);
        auto it = m_systems.find(type);
        if (it == m_systems.end()) return nullptr;
        return static_cast<T*>(it->second.get());
    }

    /**
     * @brief 更新所有系统
     * @param deltaTime 时间增量
     * @param entityManager 实体管理器
     * @param componentManager 组件管理器
     */
    void update(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) {
        for (auto& type : m_systemOrder) {
            m_systems[type]->update(deltaTime, entityManager, componentManager);
        }
    }

    /**
     * @brief 清空所有系统
     */
    void clear() {
        m_systems.clear();
        m_systemOrder.clear();
    }

private:
    std::unordered_map<std::type_index, std::unique_ptr<ISystem>> m_systems; ///< 系统映射
    std::vector<std::type_index> m_systemOrder;                             ///< 系统更新顺序
};

} // namespace nve::ecs
