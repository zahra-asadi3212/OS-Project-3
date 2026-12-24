#ifndef BOARD_GUARD_HPP
#define BOARD_GUARD_HPP

#include "board_lock.hpp"

class ReadGuard {

private:

    BoardLock& board;

    int thread_id;

public:

    explicit ReadGuard(
        BoardLock& lock,
        int thread = -1
    )
        : board(lock),
          thread_id(thread) {

        board.lock_read(thread_id);
    }

    ~ReadGuard() {

        board.unlock_read(thread_id);
    }

    ReadGuard(const ReadGuard&) = delete;

    ReadGuard& operator=(
        const ReadGuard&
    ) = delete;
};


class WriteGuard {

private:

    BoardLock& board;

    int thread_id;

public:

    explicit WriteGuard(
        BoardLock& lock,
        int thread = -1
    )
        : board(lock),
          thread_id(thread) {

        board.lock_write(thread_id);
    }

    ~WriteGuard() {

        board.unlock_write(thread_id);
    }

    WriteGuard(const WriteGuard&) = delete;

    WriteGuard& operator=(
        const WriteGuard&
    ) = delete;
};

#endif
