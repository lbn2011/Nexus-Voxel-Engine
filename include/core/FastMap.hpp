#pragma once

#include "core/Types.hpp"
#include <vector>
#include <unordered_map>
#include <functional>

namespace nve {

template<typename T>
class FastMap {
private:
    struct FastMapKey {
        virtual ~FastMapKey() = default;
        virtual int getFactorToNext() const = 0;
        virtual T getValue(int mapIndex) const = 0;
        virtual int replaceIn(int mapIndex, const std::any& value) const = 0;
        virtual int toPartialMapIndex(const std::any& value) const = 0;
    };
    
    template<typename PropertyType>
    class BinaryFastMapKey : public FastMapKey {
    private:
        PropertyType property;
        byte firstBitInValue;
        byte firstBitAfterValue;
        std::vector<std::any> values;
        std::unordered_map<std::any, int> valueToIndex;
        
    public:
        BinaryFastMapKey(PropertyType prop, int mapFactor);
        int getFactorToNext() const override;
        T getValue(int mapIndex) const override;
        int replaceIn(int mapIndex, const std::any& value) const override;
        int toPartialMapIndex(const std::any& value) const override;
    };
    
    std::vector<FastMapKey*> keys;
    std::vector<T> valueMatrix;
    std::unordered_map<void*, int> toKeyIndex;
    std::unordered_set<void*> propertySet;
    
    int getKeyIndex(void* property) const;
    FastMapKey* getKeyFor(void* property) const;
    
public:
    FastMap(const std::vector<void*>& properties, const std::unordered_map<std::unordered_map<void*, std::any>, T>& valuesMap, bool compact = false);
    ~FastMap();
    
    T get(const std::unordered_map<void*, std::any>& properties) const;
    T with(int oldIndex, void* property, const std::any& value) const;
    int getIndex(const std::unordered_map<void*, std::any>& properties) const;
    T getByIndex(int index) const;
    
    int size() const { return static_cast<int>(valueMatrix.size()); }
    bool contains(const std::unordered_map<void*, std::any>& properties) const;
};

} // namespace nve