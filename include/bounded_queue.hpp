#ifndef BOUNDED_QUEUE_HPP
#define BOUNDED_QUEUE_HPP

#include <queue>
#include <mutex>
#include <semaphore>
#include <stdexcept>
#include <cstddef>

template <typename T>
class BoundedQueue {

private:

    std::queue<T> queue;
    std::mutex queue_mutex;

    static std::ptrdiff_t checked_capacity(std::ptrdiff_t capacity) {

        if (capacity <= 0 || capacity > 1024) {
            throw std::invalid_argument("Invalid queue capacity");
        }

        return capacity;
    }

    std::counting_semaphore<1024> empty_slots;
    std::counting_semaphore<1024> full_slots;
public:

     explicit BoundedQueue(std::ptrdiff_t capacity)
        : empty_slots(checked_capacity(capacity)),
          full_slots(0) {
    }

    void push(const T& item) {

        empty_slots.acquire();

        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            queue.push(item);
        }

        full_slots.release();
    }

    T pop() {

        full_slots.acquire();

        T item;

        {
            std::lock_guard<std::mutex> lock(queue_mutex);

            item = queue.front();
            queue.pop();
        }

        empty_slots.release();

        return item;
    }

    std::size_t size() {

        std::lock_guard<std::mutex> lock(queue_mutex);

        return queue.size();
    }
};

#endif
