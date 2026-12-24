#ifndef RW_BOARD_LOCK_HPP
#define RW_BOARD_LOCK_HPP

#include <mutex>
#include <condition_variable>

#include "board_lock.hpp"
#include "logger.hpp"

class RWBoardLock : public BoardLock {

private:

    std::mutex state_mutex;

    std::condition_variable state_cv;

    int active_readers = 0;

    int waiting_writers = 0;

    bool writing = false;

    Logger* logger;

    void log_state(
        const std::string& event,
        int thread
    );

public:

    explicit RWBoardLock(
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

    void wait_for_waiting_writer();
};

#endif
