#ifndef BOARD_GUARD_HPP
#define BOARD_GUARD_HPP

#include "board_lock.hpp"

class ReadGuard {

private:

    BoardLock& board;

public:

    explicit ReadGuard(BoardLock& lock)
        : board(lock) {

        board.lock_read();
    }

    ~ReadGuard() {

        board.unlock_read();
    }

    ReadGuard(const ReadGuard&) = delete;

    ReadGuard& operator=(
        const ReadGuard&
    ) = delete;
};

class WriteGuard {

private:

    BoardLock& board;

public:

    explicit WriteGuard(BoardLock& lock)
        : board(lock) {

        board.lock_write();
    }

    ~WriteGuard() {

        board.unlock_write();
    }

    WriteGuard(const WriteGuard&) = delete;

    WriteGuard& operator=(
        const WriteGuard&
    ) = delete;
};

#endif
