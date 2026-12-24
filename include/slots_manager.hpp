#ifndef SLOTS_MANAGER_HPP
#define SLOTS_MANAGER_HPP

#include <semaphore>
#include <mutex>

#include "logger.hpp"

class SlotsManager {

private:

    const int capacity;

    std::counting_semaphore<> slots;

    int active = 0;

    std::mutex state_mutex;

    Logger* logger;

    static int checked_capacity(int value);

public:

    explicit SlotsManager(
        int count,
        Logger* event_logger = nullptr
    );

    void acquire(
        int id,
        int worker
    );

    void release(
        int id,
        int worker
    );

    int get_active();
};

#endif
