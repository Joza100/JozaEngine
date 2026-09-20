#include <array>
#include <atomic>
#include <cassert>
#include <memory>
#include <vector>

template <typename T, std::size_t s>
struct StaticList {
    std::array<T, s> array;
    int count;
    inline StaticList() : count(0){}
    inline void add(T item){
        assert(count < s);
        array[count++] = item;
    }
    inline void clear(){
        count = 0;
    }
    inline std::array<T, s>::iterator begin(){
        return array.begin();
    }
    inline std::array<T, s>::iterator end(){
        return array.begin() + count;
    }
};
template<typename T> 
struct DefaultCtrPointer {
    std::unique_ptr<T> pointer;
    DefaultCtrPointer() : pointer (std::make_unique<T>()) {}
    T& get(){
        return *pointer.get();
    }
};
template<typename T>
struct DynamicStack { // Uses dynamic memory, should only be used if not allocated often
    std::vector<T> stack;

    inline void push(T data){
        stack.push_back(data);
    }
    inline T pop(){
        T last = stack.back();
        stack.pop_back();
        return last;
    }
    /*inline T& operator [](int i){ // USING THIS MIGHT INVALIDATE THE REFERENCE
        if (i >= stack.size()) {
            stack.resize(i + 1); 
        }
        return stack[i];
    }*/
};
struct Spinlock {
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
    void wait(){
        while (flag.test_and_set(std::memory_order_acquire));
    }
    void clear(){
        flag.clear(std::memory_order_release);
    }
};
struct SpinlockGuard {
    Spinlock &spinlock;
    SpinlockGuard(Spinlock &spinlock) : spinlock (spinlock){
        spinlock.wait();
    }
    ~SpinlockGuard(){
        spinlock.clear();
    }
};