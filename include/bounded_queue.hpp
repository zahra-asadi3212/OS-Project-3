#ifndef BOUNDED_QUEUE_HPP
#define BOUNDED_QUEUE_HPP

#include <queue>
#include <mutex>
#include <semaphore>
#include <stdexcept>
#include <cstddef>
#include <utility>

template <typename T>
class BoundedQueue {

private:

    std::queue<T> queue;

    std::mutex queue_mutex;

    static std::ptrdiff_t checked_capacity(
        std::ptrdiff_t capacity
    ) {

        if (capacity <= 0 ||
            capacity >
                std::counting_semaphore<>::max()) {

            throw std::invalid_argument(
                "Invalid queue capacity"
            );
        }

        return capacity;
    }

    std::counting_semaphore<> empty_slots;

    std::counting_semaphore<> full_slots;

public:

    explicit BoundedQueue(
        std::ptrdiff_t capacity
    )
        : empty_slots(checked_capacity(capacity)),
          full_slots(0) {}

    template <typename Callback>
    std::size_t push(
        const T& item,
        Callback on_push
    ) {

        empty_slots.acquire();

        std::size_t queue_size;

        {
            std::lock_guard<std::mutex>
                lock(queue_mutex);

            queue.push(item);

            queue_size = queue.size();

            on_push(item, queue_size);
        }

        full_slots.release();

        return queue_size;
    }

    std::size_t push(const T& item) {

        return push(
            item,
            [](const T&, std::size_t) {}
        );
    }

    template <typename Callback>
    std::pair<T, std::size_t> pop_with_size(
        Callback on_pop
    ) {

        full_slots.acquire();

        T item;

        std::size_t queue_size;

        {
            std::lock_guard<std::mutex>
                lock(queue_mutex);

            item = queue.front();

            queue.pop();

            queue_size = queue.size();

            on_pop(item, queue_size);
        }

        empty_slots.release();

        return {item, queue_size};
    }

    std::pair<T, std::size_t> pop_with_size() {

        return pop_with_size(
            [](const T&, std::size_t) {}
        );
    }

    T pop() {

        return pop_with_size().first;
    }

    std::size_t size() {

        std::lock_guard<std::mutex>
            lock(queue_mutex);

        return queue.size();
    }
};

#endif
