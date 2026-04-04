#pragma once

#include "core/FastMap.hpp"
#include "core/LogManager.hpp"

namespace nve {

template<typename T>
FastMap<T>::FastMap(const std::vector<void*>& properties, const std::unordered_map<std::unordered_map<void*, std::any>, T>& valuesMap, bool compact) {
    int factorUpTo = 1;
    
    for (void* prop : properties) {
        FastMapKey* key = new BinaryFastMapKey<void*>(prop, factorUpTo);
        keys.push_back(key);
        toKeyIndex[prop] = keys.size() - 1;
        propertySet.insert(prop);
        factorUpTo *= key->getFactorToNext();
    }
    
    valueMatrix.resize(factorUpTo);
    
    for (const auto& entry : valuesMap) {
        int index = getIndex(entry.first);
        if (index >= 0 && index < valueMatrix.size()) {
            valueMatrix[index] = entry.second;
        }
    }
}

template<typename T>
FastMap<T>::~FastMap() {
    for (FastMapKey* key : keys) {
        delete key;
    }
}

template<typename T>
int FastMap<T>::getKeyIndex(void* property) const {
    auto it = toKeyIndex.find(property);
    return it != toKeyIndex.end() ? it->second : -1;
}

template<typename T>
typename FastMap<T>::FastMapKey* FastMap<T>::getKeyFor(void* property) const {
    int index = getKeyIndex(property);
    return index >= 0 ? keys[index] : nullptr;
}

template<typename T>
T FastMap<T>::get(const std::unordered_map<void*, std::any>& properties) const {
    int index = getIndex(properties);
    return index >= 0 ? valueMatrix[index] : T();
}

template<typename T>
T FastMap<T>::with(int oldIndex, void* property, const std::any& value) const {
    FastMapKey* key = getKeyFor(property);
    if (!key) {
        return T();
    }
    
    int newIndex = key->replaceIn(oldIndex, value);
    return newIndex >= 0 ? valueMatrix[newIndex] : T();
}

template<typename T>
int FastMap<T>::getIndex(const std::unordered_map<void*, std::any>& properties) const {
    int index = 0;
    for (const auto& entry : properties) {
        FastMapKey* key = getKeyFor(entry.first);
        if (!key) {
            return -1;
        }
        int partialIndex = key->toPartialMapIndex(entry.second);
        if (partialIndex < 0) {
            return -1;
        }
        index += partialIndex;
    }
    return index;
}

template<typename T>
T FastMap<T>::getByIndex(int index) const {
    if (index >= 0 && index < valueMatrix.size()) {
        return valueMatrix[index];
    }
    return T();
}

template<typename T>
bool FastMap<T>::contains(const std::unordered_map<void*, std::any>& properties) const {
    return getIndex(properties) >= 0;
}

template<typename T>
template<typename PropertyType>
FastMap<T>::BinaryFastMapKey<PropertyType>::BinaryFastMapKey(PropertyType prop, int mapFactor) {
    property = prop;
    
    // 假设属性有有限的可能值
    // 这里简化实现，实际需要根据具体属性类型获取可能的值
    values = {0, 1, 2, 3, 4, 5, 6, 7};
    for (int i = 0; i < values.size(); ++i) {
        valueToIndex[values[i]] = i;
    }
    
    int numValues = static_cast<int>(values.size());
    int addedFactor = 1;
    while (addedFactor < numValues) {
        addedFactor <<= 1;
    }
    
    int setBitInBaseFactor = 0;
    int temp = mapFactor;
    while (temp > 1) {
        temp >>= 1;
        setBitInBaseFactor++;
    }
    
    int setBitInAddedFactor = 0;
    temp = addedFactor;
    while (temp > 1) {
        temp >>= 1;
        setBitInAddedFactor++;
    }
    
    firstBitInValue = static_cast<byte>(setBitInBaseFactor);
    firstBitAfterValue = static_cast<byte>(setBitInBaseFactor + setBitInAddedFactor);
}

template<typename T>
template<typename PropertyType>
int FastMap<T>::BinaryFastMapKey<PropertyType>::getFactorToNext() const {
    return 1 << (firstBitAfterValue - firstBitInValue);
}

template<typename T>
template<typename PropertyType>
T FastMap<T>::BinaryFastMapKey<PropertyType>::getValue(int mapIndex) const {
    int clearAbove = mapIndex & ((1 << firstBitAfterValue) - 1);
    int internalIndex = clearAbove >> firstBitInValue;
    if (internalIndex < 0 || internalIndex >= values.size()) {
        return T();
    }
    return std::any_cast<T>(values[internalIndex]);
}

template<typename T>
template<typename PropertyType>
int FastMap<T>::BinaryFastMapKey<PropertyType>::replaceIn(int mapIndex, const std::any& value) const {
    int newPartialIndex = toPartialMapIndex(value);
    if (newPartialIndex < 0) {
        return -1;
    }
    
    int keepMask = ~((1 << firstBitAfterValue) - 1) | ((1 << firstBitInValue) - 1);
    return (keepMask & mapIndex) | newPartialIndex;
}

template<typename T>
template<typename PropertyType>
int FastMap<T>::BinaryFastMapKey<PropertyType>::toPartialMapIndex(const std::any& value) const {
    auto it = valueToIndex.find(value);
    if (it == valueToIndex.end()) {
        return -1;
    }
    return it->second << firstBitInValue;
}

} // namespace nve