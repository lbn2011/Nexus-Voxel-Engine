#pragma once

#include "core/Types.hpp"
#include <unordered_map>
#include <vector>
#include <optional>

namespace nve {

template<typename T>
class Registry {
public:
    Registry() = default;

    bool registerResource(const ResourceID& id, T resource) {
        if (m_resources.contains(id)) {
            return false;
        }
        m_resources.insert(std::make_pair(id, std::move(resource)));
        m_order.push_back(id);
        return true;
    }

    [[nodiscard]] std::optional<std::reference_wrapper<T>> get(const ResourceID& id) {
        auto it = m_resources.find(id);
        if (it != m_resources.end()) {
            return std::ref(it->second);
        }
        return std::nullopt;
    }

    [[nodiscard]] std::optional<std::reference_wrapper<const T>> get(const ResourceID& id) const {
        auto it = m_resources.find(id);
        if (it != m_resources.end()) {
            return std::cref(it->second);
        }
        return std::nullopt;
    }

    [[nodiscard]] bool has(const ResourceID& id) const {
        return m_resources.contains(id);
    }

    [[nodiscard]] const Vector<ResourceID>& getOrder() const {
        return m_order;
    }

    [[nodiscard]] usize size() const {
        return m_resources.size();
    }

    void clear() {
        m_resources.clear();
        m_order.clear();
    }

private:
    HashMap<ResourceID, T> m_resources;
    Vector<ResourceID> m_order;
};

} // namespace nve
