#include <atomic>
#include <iostream>
#include <utility>

template<typename T>
class mysharedptr {
private:
    std::atomic<int>* cnt = nullptr;
    T* ptr = nullptr;

    void release() {
        if (cnt != nullptr) {
            // Decrement atomically; fetch_sub returns the previous value
            if (cnt->fetch_sub(1, std::memory_order_acq_rel) == 1) {
                delete ptr;
                delete cnt;
            }
            ptr = nullptr;
            cnt = nullptr;
        }
    }

public:
    // 1. Default / Raw Pointer Constructor
    explicit mysharedptr(T* ptr1 = nullptr) : ptr(ptr1) {
        if (ptr != nullptr) {
            cnt = new std::atomic<int>(1);
        }
    }

    // 2. Copy Constructor
    mysharedptr(const mysharedptr& other) : cnt(other.cnt), ptr(other.ptr) {
        if (cnt != nullptr) {
            cnt->fetch_add(1, std::memory_order_relaxed);
        }
    }

    // 3. Copy Assignment Operator
    mysharedptr& operator=(const mysharedptr& other) {
        if (this != &other) {
            release();
            ptr = other.ptr;
            cnt = other.cnt;
            if (cnt != nullptr) {
                cnt->fetch_add(1, std::memory_order_relaxed);
            }
        }
        return *this;
    }

    // 4. Move Constructor
    mysharedptr(mysharedptr&& other) noexcept : cnt(other.cnt), ptr(other.ptr) {
        other.ptr = nullptr;
        other.cnt = nullptr;
    }

    // 5. Move Assignment Operator
    mysharedptr& operator=(mysharedptr&& other) noexcept {
        if (this != &other) {
            release();
            ptr = other.ptr;
            cnt = other.cnt;
            other.ptr = nullptr;
            other.cnt = nullptr;
        }
        return *this;
    }

    // 6. Destructor
    ~mysharedptr() {
        release();
    }

    // Reset ownership
    void reset(T* ptr1 = nullptr) {
        if (ptr != ptr1) {
            release();
            ptr = ptr1;
            if (ptr != nullptr) {
                cnt = new std::atomic<int>(1);
            }
        }
    }

    // Observers & Operators
    T* get() const { return ptr; }
    T* operator->() const { return ptr; }
    T& operator*() const { return *ptr; }
    explicit operator bool() const { return ptr != nullptr; }

    int use_count() const {
        return cnt ? cnt->load(std::memory_order_relaxed) : 0;
    }

    void printcnt() const {
        std::cout << use_count() << std::endl;
    }
};

// Companion helper (similar to std::make_shared)
template<typename T, typename... Args>
mysharedptr<T> make_myshared(Args&&... args) {
    return mysharedptr<T>(new T(std::forward<Args>(args)...));
}

int main() {
    auto ptr = make_myshared<int>(42);
    mysharedptr<int> ptr1(ptr);
    mysharedptr<int> ptr2(ptr);
    ptr.printcnt(); // 3

    mysharedptr<int> ptr4;
    ptr4 = ptr;
    ptr.printcnt(); // 4

    // Reset ptr4 to manage a new resource
    ptr4.reset(new int(100));
    ptr4.printcnt(); // 1
    ptr.printcnt();  // 3

    // Move ownership from ptr4 to ptr5
    mysharedptr<int> ptr5 = std::move(ptr4);
    ptr4.printcnt(); // 0
    ptr5.printcnt(); // 1
    std::cout << "ptr5 value: " << *ptr5 << std::endl; // 100

    return 0;
}
