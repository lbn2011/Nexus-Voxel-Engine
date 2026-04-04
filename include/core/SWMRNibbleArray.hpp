#pragma once

#include "core/Types.hpp"
#include <atomic>
#include <vector>
#include <thread>
#include <deque>

namespace nve {

class SWMRNibbleArray {
private:
    static constexpr int INIT_STATE_NULL = 0;
    static constexpr int INIT_STATE_UNINIT = 1;
    static constexpr int INIT_STATE_INIT = 2;
    static constexpr int INIT_STATE_HIDDEN = 3;
    
    static constexpr int ARRAY_SIZE = 16 * 16 * 16 / (8 / 4); // 4096 blocks / 2 = 2048 bytes
    
    static thread_local std::deque<byte*> WORKING_BYTES_POOL;
    
    static byte* allocateBytes();
    static void freeBytes(byte* bytes);
    
    static bool isAllZero(const byte* data);
    
    // Updating state (single writer)
    int stateUpdating = INIT_STATE_NULL;
    byte* storageUpdating = nullptr;
    bool updatingDirty = false;
    
    // Visible state (multiple readers)
    std::atomic<int> stateVisible{INIT_STATE_NULL};
    std::atomic<byte*> storageVisible{nullptr};
    
    // Mutex for synchronization
    std::mutex updateMutex;
    
public:
    SWMRNibbleArray() = default;
    ~SWMRNibbleArray();
    
    int getVisible(int index) const;
    void set(int index, int value);
    bool updateVisible();
    bool isDirty() const { return updatingDirty; }
    
    void setHidden(bool hidden);
    bool isHidden() const { return stateVisible == INIT_STATE_HIDDEN; }
    
    void swapUpdatingAndMarkDirty();
    
    static constexpr int getArraySize() { return ARRAY_SIZE; }
};

} // namespace nve