#pragma once
// Hands values from one core to the other. Only one may push and only one may pop, then no locks are needed.
#include <stdint.h>
#include <atomic>

template <class T, uint32_t SIZE> class Queue {
    static_assert((SIZE & (SIZE - 1)) == 0, "must be a power of 2");

public:
    uint32_t free() const {
        return SIZE - (head.load(std::memory_order_relaxed) - tail.load(std::memory_order_acquire));
    }

    // Only if there is something free
    void push(const T &value) {
        uint32_t position = head.load(std::memory_order_relaxed);
        values[position % SIZE] = value;
        head.store(position + 1, std::memory_order_release);
    }

    // false = empty
    bool pop(T &value) {
        uint32_t position = tail.load(std::memory_order_relaxed);
        if (position == head.load(std::memory_order_acquire)) return false;
        value = values[position % SIZE];
        tail.store(position + 1, std::memory_order_release);
        return true;
    }

private:
    T values[SIZE];
    std::atomic<uint32_t> head = 0, tail = 0;
};
