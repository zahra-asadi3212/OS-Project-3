#include "rw_board_lock.hpp"

RWBoardLock::RWBoardLock(
    Logger* event_logger
)
    : logger(event_logger) {}

void RWBoardLock::log_state(
    const std::string& event,
    int thread
) {

    if (logger != nullptr) {

        logger->log(
            event,
            -1,
            thread,
            active_readers,
            writing ? 1 : 0,
            waiting_writers
        );
    }
}

void RWBoardLock::lock_read(
    int thread
) {

    std::unique_lock<std::mutex>
        lock(state_mutex);

    state_cv.wait(lock, [&]() {

        return !writing &&
               waiting_writers == 0;
    });

    active_readers++;

    log_state(
        "read_enter",
        thread
    );
}

void RWBoardLock::unlock_read(
    int thread
) {

    std::lock_guard<std::mutex>
        lock(state_mutex);

    active_readers--;

    log_state(
        "read_exit",
        thread
    );

    if (active_readers == 0) {

        state_cv.notify_all();
    }
}

void RWBoardLock::lock_write(
    int thread
) {

    std::unique_lock<std::mutex>
        lock(state_mutex);

    waiting_writers++;

    log_state(
        "write_wait",
        thread
    );

    state_cv.notify_all();

    state_cv.wait(lock, [&]() {

        return !writing &&
               active_readers == 0;
    });

    waiting_writers--;

    writing = true;

    log_state(
        "write_enter",
        thread
    );
}

void RWBoardLock::unlock_write(
    int thread
) {

    std::lock_guard<std::mutex>
        lock(state_mutex);

    writing = false;

    log_state(
        "write_exit",
        thread
    );

    state_cv.notify_all();
}

void RWBoardLock::wait_for_waiting_writer() {

    std::unique_lock<std::mutex>
        lock(state_mutex);

    state_cv.wait(lock, [&]() {

        return waiting_writers > 0;
    });
}
