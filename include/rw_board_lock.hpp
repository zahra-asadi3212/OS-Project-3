#ifndef RW_BOARD_LOCK_HPP
#define RW_BOARD_LOCK_HPP

#include "board_lock.hpp"

#include <mutex>
#include <condition_variable>

class RWBoardLock : public BoardLock {

private:

    std::mutex state_mutex;

    std::condition_variable state_cv;

    int active_readers = 0;

    int waiting_writers = 0;

    bool writing = false;

public:

    void lock_read() override;
    void wait_for_waiting_writer();
    void unlock_read() override;

    void lock_write() override;

    void unlock_write() override;
};

#endif
