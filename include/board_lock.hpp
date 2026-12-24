#ifndef BOARD_LOCK_HPP
#define BOARD_LOCK_HPP

class BoardLock {

public:

    virtual ~BoardLock() = default;

    virtual void lock_read(
        int thread = -1
    ) = 0;

    virtual void unlock_read(
        int thread = -1
    ) = 0;

    virtual void lock_write(
        int thread = -1
    ) = 0;

    virtual void unlock_write(
        int thread = -1
    ) = 0;
};

#endif
