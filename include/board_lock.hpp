#ifndef BOARD_LOCK_HPP
#define BOARD_LOCK_HPP

class BoardLock {

public:

    virtual ~BoardLock() = default;

    virtual void lock_read() = 0;

    virtual void unlock_read() = 0;

    virtual void lock_write() = 0;

    virtual void unlock_write() = 0;
};

#endif
