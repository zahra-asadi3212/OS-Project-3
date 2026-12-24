#ifndef GLOBAL_BOARD_LOCK_HPP
#define GLOBAL_BOARD_LOCK_HPP

#include "board_lock.hpp"
#include <mutex>

class GlobalBoardLock : public BoardLock {

private:

    std::mutex board_mutex;

public:

    void lock_read() override;

    void unlock_read() override;

    void lock_write() override;

    void unlock_write() override;
};

#endif
