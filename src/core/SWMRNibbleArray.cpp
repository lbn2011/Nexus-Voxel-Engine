#include "core/SWMRNibbleArray.hpp"
#include "core/LogManager.hpp"

namespace nve {

thread_local std::deque<byte*> SWMRNibbleArray::WORKING_BYTES_POOL;

/**
 * @brief 分配字节数组
 * @return 分配的字节数组指针
 */
byte* SWMRNibbleArray::allocateBytes() {
    if (!WORKING_BYTES_POOL.empty()) {
        byte* bytes = WORKING_BYTES_POOL.front();
        WORKING_BYTES_POOL.pop_front();
        return bytes;
    }
    return new byte[ARRAY_SIZE]();
}

/**
 * @brief 释放字节数组
 * @param bytes 要释放的字节数组指针
 */
void SWMRNibbleArray::freeBytes(byte* bytes) {
    if (bytes) {
        WORKING_BYTES_POOL.push_back(bytes);
    }
}

/**
 * @brief 检查数据是否全为零
 * @param data 数据指针
 * @return 是否全为零
 */
bool SWMRNibbleArray::isAllZero(const byte* data) {
    for (int i = 0; i < ARRAY_SIZE; ++i) {
        if (data[i] != 0) {
            return false;
        }
    }
    return true;
}

/**
 * @brief SWMRNibbleArray 析构函数
 */
SWMRNibbleArray::~SWMRNibbleArray() {
    if (storageUpdating) {
        freeBytes(storageUpdating);
    }
    if (storageVisible) {
        delete[] storageVisible;
    }
}

/**
 * @brief 获取可见存储中的值
 * @param index 索引
 * @return 存储的值
 */
int SWMRNibbleArray::getVisible(int index) const {
    const byte* visibleBytes = storageVisible.load(std::memory_order_acquire);
    if (!visibleBytes) {
        return 0;
    }
    
    const byte value = visibleBytes[index >> 1];
    return ((value >> ((index & 1) << 2)) & 0xF);
}

/**
 * @brief 设置值
 * @param index 索引
 * @param value 值
 */
void SWMRNibbleArray::set(int index, int value) {
    if (!updatingDirty) {
        swapUpdatingAndMarkDirty();
    }
    
    int shift = (index & 1) << 2;
    int i = index >> 1;
    storageUpdating[i] = static_cast<byte>(
        (storageUpdating[i] & (0xF0 >> shift)) | (value << shift)
    );
}

/**
 * @brief 交换更新存储并标记为脏
 */
void SWMRNibbleArray::swapUpdatingAndMarkDirty() {
    int currentState = stateVisible.load(std::memory_order_acquire);
    byte* currentStorage = storageVisible.load(std::memory_order_acquire);
    
    switch (currentState) {
        case INIT_STATE_NULL:
            stateUpdating = INIT_STATE_UNINIT;
            storageUpdating = allocateBytes();
            break;
        case INIT_STATE_UNINIT:
            stateUpdating = INIT_STATE_UNINIT;
            storageUpdating = allocateBytes();
            break;
        case INIT_STATE_INIT:
        case INIT_STATE_HIDDEN:
            stateUpdating = INIT_STATE_INIT;
            storageUpdating = allocateBytes();
            if (currentStorage) {
                std::memcpy(storageUpdating, currentStorage, ARRAY_SIZE);
            }
            break;
        default:
            NVE_CORE_ERROR("SWMRNibbleArray: Invalid state {}", currentState);
            stateUpdating = INIT_STATE_UNINIT;
            storageUpdating = allocateBytes();
            break;
    }
    
    updatingDirty = true;
}

/**
 * @brief 更新可见存储
 * @return 是否更新成功
 */
bool SWMRNibbleArray::updateVisible() {
    if (!updatingDirty) {
        return false;
    }
    
    std::lock_guard<std::mutex> lock(updateMutex);
    
    if (stateUpdating == INIT_STATE_NULL || stateUpdating == INIT_STATE_UNINIT) {
        if (storageVisible) {
            delete[] storageVisible;
            storageVisible.store(nullptr, std::memory_order_release);
        }
        stateVisible.store(INIT_STATE_UNINIT, std::memory_order_release);
    } else {
        if (isAllZero(storageUpdating)) {
            if (storageVisible) {
                delete[] storageVisible;
                storageVisible.store(nullptr, std::memory_order_release);
            }
            stateVisible.store(INIT_STATE_UNINIT, std::memory_order_release);
        } else {
            byte* currentVisible = storageVisible.load(std::memory_order_acquire);
            if (!currentVisible) {
                byte* newStorage = new byte[ARRAY_SIZE];
                std::memcpy(newStorage, storageUpdating, ARRAY_SIZE);
                storageVisible.store(newStorage, std::memory_order_release);
            } else {
                std::memcpy(currentVisible, storageUpdating, ARRAY_SIZE);
            }
            stateVisible.store(stateUpdating, std::memory_order_release);
        }
    }
    
    if (storageUpdating != storageVisible.load(std::memory_order_acquire)) {
        freeBytes(storageUpdating);
    }
    storageUpdating = storageVisible.load(std::memory_order_acquire);
    updatingDirty = false;
    
    return true;
}

/**
 * @brief 设置是否隐藏
 * @param hidden 是否隐藏
 */
void SWMRNibbleArray::setHidden(bool hidden) {
    if (hidden) {
        stateUpdating = INIT_STATE_HIDDEN;
        updatingDirty = true;
        updateVisible();
    } else {
        if (stateVisible == INIT_STATE_HIDDEN) {
            stateUpdating = INIT_STATE_INIT;
            storageUpdating = allocateBytes();
            updatingDirty = true;
            updateVisible();
        }
    }
}

} // namespace nve