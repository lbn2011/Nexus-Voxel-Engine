#pragma once

#include "ecs\Entity.hpp"
#include "ecs\Component.hpp"
#include "core\LogManager.hpp"
#include <vector>
#include <functional>
#include <unordered_set>

namespace nve::ecs {

class ISystem {
public:
    virtual ~ISystem() = default;
    virtual void update(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) = 0;
};

template<typename... Components>
class System : public ISystem {
public:
    System() = default;
    ~System() override = default;

    void update(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) override {
        updateImpl(deltaTime, entityManager, componentManager);
    }

protected:
    virtual void updateImpl(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) = 0;
};

class SystemManager {
public:
    SystemManager() = default;
    ~SystemManager() = default;

    template<typename T, typename... Args>
    void registerSystem(Args&&... args) {
        std::type_index type = typeid(T);
        assert(!m_systems.contains(type) && "System already registered!");
        m_systems[type] = std::make_unique<T>(std::forward<Args>(args)...);
        m_systemOrder.push_back(type);
    }

    template<typename T>
    T* getSystem() {
        std::type_index type = typeid(T);
        auto it = m_systems.find(type);
        if (it == m_systems.end()) return nullptr;
        return static_cast<T*>(it->second.get());
    }

    void update(float deltaTime, EntityManager& entityManager, ComponentManager& componentManager) {
        for (auto& type : m_systemOrder) {
            m_systems[type]->update(deltaTime, entityManager, componentManager);
        }
    }

    void clear() {
        m_systems.clear();
        m_systemOrder.clear();
    }

private:
    std::unordered_map<std::type_index, std::unique_ptr<ISystem>> m_systems;
    std::vector<std::type_index> m_systemOrder;
};

} // namespace nve::ecs
