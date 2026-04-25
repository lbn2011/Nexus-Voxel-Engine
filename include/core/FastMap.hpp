#pragma once

#include "core/Types.hpp"
#include <vector>
#include <unordered_map>
#include <functional>

namespace nve {

/**
 * @brief 快速映射类，用于高效存储和查询键值对
 * @tparam T 值类型
 */
template<typename T>
class FastMap {
private:
    /**
     * @brief 快速映射键接口
     */
    struct FastMapKey {
        virtual ~FastMapKey() = default;
        /**
         * @brief 获取到下一个键的因子
         * @return 因子
         */
        virtual int getFactorToNext() const = 0;
        /**
         * @brief 根据映射索引获取属性值
         * @param mapIndex 映射索引
         * @return 属性值（std::any）
         */
        virtual std::any getValue(int mapIndex) const = 0;
        /**
         * @brief 在映射索引中替换值
         * @param mapIndex 映射索引
         * @param value 新值
         * @return 新的映射索引
         */
        virtual int replaceIn(int mapIndex, const std::any& value) const = 0;
        /**
         * @brief 将值转换为部分映射索引
         * @param value 值
         * @return 部分映射索引
         */
        virtual int toPartialMapIndex(const std::any& value) const = 0;
    };
    
    /**
     * @brief 二进制快速映射键类
     * @tparam PropertyType 属性类型
     */
    template<typename PropertyType>
    class BinaryFastMapKey : public FastMapKey {
    private:
        PropertyType property;
        byte firstBitInValue;
        byte firstBitAfterValue;
        std::vector<std::any> values;
        std::unordered_map<std::any, int> valueToIndex;
        
    public:
        /**
         * @brief 构造函数
         * @param prop 属性
         * @param possibleValues 属性的可能值列表
         * @param mapFactor 映射因子
         */
        BinaryFastMapKey(PropertyType prop, const std::vector<std::any>& possibleValues, int mapFactor);
        /**
         * @brief 获取到下一个键的因子
         * @return 因子
         */
        int getFactorToNext() const override;
        /**
         * @brief 根据映射索引获取值
         * @param mapIndex 映射索引
         * @return 值
         */
        T getValue(int mapIndex) const override;
        /**
         * @brief 在映射索引中替换值
         * @param mapIndex 映射索引
         * @param value 新值
         * @return 新的映射索引
         */
        int replaceIn(int mapIndex, const std::any& value) const override;
        /**
         * @brief 将值转换为部分映射索引
         * @param value 值
         * @return 部分映射索引
         */
        int toPartialMapIndex(const std::any& value) const override;
    };
    
    std::vector<FastMapKey*> keys;
    std::vector<T> valueMatrix;
    std::unordered_map<void*, int> toKeyIndex;
    std::unordered_set<void*> propertySet;
    
    /**
     * @brief 获取键索引
     * @param property 属性
     * @return 键索引
     */
    int getKeyIndex(void* property) const;
    /**
     * @brief 获取属性对应的键
     * @param property 属性
     * @return 键
     */
    FastMapKey* getKeyFor(void* property) const;
    
public:
    /**
     * @brief 构造函数
     * @param properties 属性列表
     * @param propertyValues 每个属性的可能值映射
     * @param valuesMap 值映射
     * @param compact 是否紧凑
     */
    FastMap(const std::vector<void*>& properties, 
            const std::unordered_map<void*, std::vector<std::any>>& propertyValues,
            const std::unordered_map<std::unordered_map<void*, std::any>, T>& valuesMap, 
            bool compact = false);
    /**
     * @brief 析构函数
     */
    ~FastMap();
    
    /**
     * @brief 根据属性获取值
     * @param properties 属性映射
     * @return 值
     */
    T get(const std::unordered_map<void*, std::any>& properties) const;
    /**
     * @brief 在旧索引基础上替换属性值
     * @param oldIndex 旧索引
     * @param property 属性
     * @param value 新值
     * @return 新值
     */
    T with(int oldIndex, void* property, const std::any& value) const;
    /**
     * @brief 根据属性获取索引
     * @param properties 属性映射
     * @return 索引
     */
    int getIndex(const std::unordered_map<void*, std::any>& properties) const;
    /**
     * @brief 根据索引获取值
     * @param index 索引
     * @return 值
     */
    T getByIndex(int index) const;
    
    /**
     * @brief 获取大小
     * @return 大小
     */
    int size() const { return static_cast<int>(valueMatrix.size()); }
    /**
     * @brief 检查是否包含指定属性
     * @param properties 属性映射
     * @return 是否包含
     */
    bool contains(const std::unordered_map<void*, std::any>& properties) const;
};

} // namespace nve