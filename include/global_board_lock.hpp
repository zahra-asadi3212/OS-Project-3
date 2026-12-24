#ifndef GLOBAL_BOARD_LOCK_HPP
#define GLOBAL_BOARD_LOCK_HPP

#include <mutex>

#include "board_lock.hpp"
#include "logger.hpp"

class GlobalBoardLock : public BoardLock {

private:

    std::mutex board_mutex;

    Logger* logger;

public:

    explicit GlobalBoardLock(
        Logger* event_logger = nullptr
    );

    void lock_read(
        int thread = -1
    ) override;

    void unlock_read(
        int thread = -1
    ) override;

    void lock_write(
        int thread = -1
    ) override;

    void unlock_write(
        int thread = -1
    ) override;
};

#endif
