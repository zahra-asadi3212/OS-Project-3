#include "global_board_lock.hpp"

GlobalBoardLock::GlobalBoardLock(
    Logger* event_logger
)
    : logger(event_logger) {}

void GlobalBoardLock::lock_read(
    int thread
) {

    board_mutex.lock();

    if (logger != nullptr) {

        logger->log(
            "read_enter",
            -1,
            thread,
            1, 0, 0
        );
    }
}

void GlobalBoardLock::unlock_read(
    int thread
) {

    if (logger != nullptr) {

        logger->log(
            "read_exit",
            -1,
            thread,
            0, 0, 0
        );
    }

    board_mutex.unlock();
}

void GlobalBoardLock::lock_write(
    int thread
) {

    board_mutex.lock();

    if (logger != nullptr) {

        logger->log(
            "write_enter",
            -1,
            thread,
            0, 1, 0
        );
    }
}

void GlobalBoardLock::unlock_write(
    int thread
) {

    if (logger != nullptr) {

        logger->log(
            "write_exit",
            -1,
            thread,
            0, 0, 0
        );
    }

    board_mutex.unlock();
}
