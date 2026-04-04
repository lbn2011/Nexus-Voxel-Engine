#pragma once

#include "core/Types.hpp"
#include <unordered_map>
#include <vector>
#include <optional>

namespace nve {

/**
 * @brief 资源注册表类，用于注册和管理资源
 * @tparam T 资源类型
 */
template<typename T>
class Registry {
public:
    /**
     * @brief 构造函数
     */
    Registry() = default;

    /**
     * @brief 注册资源
     * @param id 资源 ID
     * @param resource 资源
     * @return 是否注册成功
     */
    bool registerResource(const ResourceID& id, T resource) {
        if (m_resources.contains(id)) {
            return false;
        }
        m_resources.insert(std::make_pair(id, std::move(resource)));
        m_order.push_back(id);
        return true;
    }

    /**
     * @brief 获取资源
     * @param id 资源 ID
     * @return 资源引用，若不存在则返回 std::nullopt
     */
    [[nodiscard]] std::optional<std::reference_wrapper<T>> get(const ResourceID& id) {
        auto it = m_resources.find(id);
        if (it != m_resources.end()) {
            return std::ref(it->second);
        }
        return std::nullopt;
    }

    /**
     * @brief 获取资源（常量版本）
     * @param id 资源 ID
     * @return 常量资源引用，若不存在则返回 std::nullopt
     */
    [[nodiscard]] std::optional<std::reference_wrapper<const T>> get(const ResourceID& id) const {
        auto it = m_resources.find(id);
        if (it != m_resources.end()) {
            return std::cref(it->second);
        }
        return std::nullopt;
    }

    /**
     * @brief 检查资源是否存在
     * @param id 资源 ID
     * @return 是否存在
     */
    [[nodiscard]] bool has(const ResourceID& id) const {
        return m_resources.contains(id);
    }

    /**
     * @brief 获取资源注册顺序
     * @return 资源 ID 列表
     */
    [[nodiscard]] const Vector<ResourceID>& getOrder() const {
        return m_order;
    }

    /**
     * @brief 获取资源数量
     * @return 资源数量
     */
    [[nodiscard]] usize size() const {
        return m_resources.size();
    }

    /**
     * @brief 清空所有资源
     */
    void clear() {
        m_resources.clear();
        m_order.clear();
    }

private:
    HashMap<ResourceID, T> m_resources; ///< 资源映射
    Vector<ResourceID> m_order;         ///< 资源注册顺序
};

} // namespace nve
