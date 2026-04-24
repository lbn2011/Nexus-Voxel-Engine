#pragma once

#include <atomic>
#include <cstddef>
#include <utility>
#include <cassert>
#include <stdexcept>

namespace nve::core {

template<typename T>
class IntrusivePtr {
public:
    constexpr IntrusivePtr() noexcept : ptr_(nullptr) {}

    constexpr IntrusivePtr(std::nullptr_t) noexcept : ptr_(nullptr) {}

    explicit IntrusivePtr(T* ptr) noexcept : ptr_(ptr) {
        if (ptr_) {
            ptr_->retain();
        }
    }

    IntrusivePtr(const IntrusivePtr& other) noexcept : ptr_(other.ptr_) {
        if (ptr_) {
            ptr_->retain();
        }
    }

    IntrusivePtr(IntrusivePtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    ~IntrusivePtr() noexcept {
        if (ptr_) {
            ptr_->release();
        }
    }

    IntrusivePtr& operator=(const IntrusivePtr& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                ptr_->release();
            }
            ptr_ = other.ptr_;
            if (ptr_) {
                ptr_->retain();
            }
        }
        return *this;
    }

    IntrusivePtr& operator=(IntrusivePtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                ptr_->release();
            }
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    IntrusivePtr& operator=(std::nullptr_t) noexcept {
        if (ptr_) {
            ptr_->release();
        }
        ptr_ = nullptr;
        return *this;
    }

    T& operator*() const { 
#ifdef NDEBUG
        return *ptr_; 
#else
        assert(ptr_ && "Attempt to dereference null IntrusivePtr");
        return *ptr_; 
#endif
    }
    T* operator->() const { 
#ifdef NDEBUG
        return ptr_; 
#else
        assert(ptr_ && "Attempt to dereference null IntrusivePtr");
        return ptr_; 
#endif
    }
    T* get() const noexcept { return ptr_; }

    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    void reset() noexcept {
        if (ptr_) {
            ptr_->release();
            ptr_ = nullptr;
        }
    }

    void reset(T* ptr) noexcept {
        if (ptr_ != ptr) {
            if (ptr_) {
                ptr_->release();
            }
            ptr_ = ptr;
            if (ptr_) {
                ptr_->retain();
            }
        }
    }

    T* release() noexcept {
        T* tmp = ptr_;
        ptr_ = nullptr;
        return tmp;
    }

    void swap(IntrusivePtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
    }

private:
    T* ptr_;
};

template<typename T, typename... Args>
IntrusivePtr<T> make_intrusive(Args&&... args) {
    return IntrusivePtr<T>(new T(std::forward<Args>(args)...));
}

template<typename T>
void swap(IntrusivePtr<T>& lhs, IntrusivePtr<T>& rhs) noexcept {
    lhs.swap(rhs);
}

template<typename T, typename U>
bool operator==(const IntrusivePtr<T>& lhs, const IntrusivePtr<U>& rhs) noexcept {
    return lhs.get() == rhs.get();
}

template<typename T, typename U>
bool operator!=(const IntrusivePtr<T>& lhs, const IntrusivePtr<U>& rhs) noexcept {
    return lhs.get() != rhs.get();
}

template<typename T>
bool operator==(const IntrusivePtr<T>& lhs, std::nullptr_t) noexcept {
    return lhs.get() == nullptr;
}

template<typename T>
bool operator==(std::nullptr_t, const IntrusivePtr<T>& rhs) noexcept {
    return rhs.get() == nullptr;
}

template<typename T>
bool operator!=(const IntrusivePtr<T>& lhs, std::nullptr_t) noexcept {
    return lhs.get() != nullptr;
}

template<typename T>
bool operator!=(std::nullptr_t, const IntrusivePtr<T>& rhs) noexcept {
    return rhs.get() != nullptr;
}

} // namespace nve::core
