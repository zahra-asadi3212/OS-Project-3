#include "slots_manager.hpp"

#include <stdexcept>

int SlotsManager::checked_capacity(
    int value
) {

    if (value <= 0 ||
        value >
            std::counting_semaphore<>::max()) {

        throw std::invalid_argument(
            "Invalid slots capacity"
        );
    }

    return value;
}

SlotsManager::SlotsManager(
    int count,
    Logger* event_logger
)
    : capacity(checked_capacity(count)),
      slots(capacity),
      logger(event_logger) {}

void SlotsManager::acquire(
    int id,
    int worker
) {

    slots.acquire();

    {
        std::lock_guard<std::mutex>
            lock(state_mutex);

        active++;

        if (logger != nullptr) {

            logger->log(
                "slot_acquire",
                id,
                worker,
                active,
                0,
                0
            );
        }
    }
}

void SlotsManager::release(
    int id,
    int worker
) {

    {
        std::lock_guard<std::mutex>
            lock(state_mutex);

        if (active <= 0) {

            throw std::logic_error(
                "Invalid slot release"
            );
        }

        active--;

        if (logger != nullptr) {

            logger->log(
                "slot_release",
                id,
                worker,
                active,
                0,
                0
            );
        }
    }

    slots.release();
}

int SlotsManager::get_active() {

    std::lock_guard<std::mutex>
        lock(state_mutex);

    return active;
}
