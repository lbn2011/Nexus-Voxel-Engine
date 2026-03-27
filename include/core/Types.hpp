#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <memory>
#include <vector>
#include <array>
#include <unordered_map>
#include <optional>
#include <expected>
#include <functional>

namespace nve {

// 基础类型别名
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;
using f32 = float;
using f64 = double;
using usize = size_t;
using isize = ptrdiff_t;

// 字符串类型
using String = std::string;
using StringView = std::string_view;

// 智能指针
template<typename T>
using UniquePtr = std::unique_ptr<T>;

template<typename T>
using SharedPtr = std::shared_ptr<T>;

template<typename T>
using WeakPtr = std::weak_ptr<T>;

// 容器类型
template<typename T, usize N>
using Array = std::array<T, N>;

template<typename T>
using Vector = std::vector<T>;

template<typename K, typename V>
using HashMap = std::unordered_map<K, V>;

// 可选类型和结果类型
template<typename T>
using Optional = std::optional<T>;

template<typename T, typename E>
using Result = std::expected<T, E>;

// 函数类型
template<typename Signature>
using Function = std::function<Signature>;

// 资源ID格式: namespace:path
struct ResourceID {
    String nameSpace;
    String path;

    ResourceID() = default;
    ResourceID(StringView ns, StringView p) : nameSpace(ns), path(p) {}
    
    static ResourceID fromString(StringView str) {
        size_t colonPos = str.find(':');
        if (colonPos != StringView::npos) {
            return ResourceID(str.substr(0, colonPos), str.substr(colonPos + 1));
        }
        return ResourceID("nve", str);
    }

    String toString() const {
        return nameSpace + ":" + path;
    }

    bool operator==(const ResourceID& other) const {
        return nameSpace == other.nameSpace && path == other.path;
    }
};

} // namespace nve

// ResourceID 的哈希函数
namespace std {
template<>
struct hash<nve::ResourceID> {
    size_t operator()(const nve::ResourceID& id) const {
        return hash<nve::String>()(id.toString());
    }
};
}
