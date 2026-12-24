#include "rw_board_lock.hpp"

void RWBoardLock::lock_read() {

    std::unique_lock<std::mutex>
        lock(state_mutex);

    state_cv.wait(lock, [&]() {

        return !writing &&
               waiting_writers == 0;
    });

    active_readers++;
}

void RWBoardLock::unlock_read() {

    std::lock_guard<std::mutex>
        lock(state_mutex);

    active_readers--;

    if (active_readers == 0) {

        state_cv.notify_all();
    }
}

void RWBoardLock::lock_write() {

    std::unique_lock<std::mutex>
        lock(state_mutex);

    waiting_writers++;
    state_cv.notify_all();
    state_cv.wait(lock, [&]() {

        return !writing &&
               active_readers == 0;
    });

    waiting_writers--;

    writing = true;
}

void RWBoardLock::unlock_write() {

    std::lock_guard<std::mutex>
        lock(state_mutex);

    writing = false;

    state_cv.notify_all();
}
void RWBoardLock::wait_for_waiting_writer() {

    std::unique_lock<std::mutex>
        lock(state_mutex);

    state_cv.wait(lock, [&]() {

        return waiting_writers > 0;
    });
}
