#include "global_board_lock.hpp"

void GlobalBoardLock::lock_read() {

    board_mutex.lock();
}

void GlobalBoardLock::unlock_read() {

    board_mutex.unlock();
}

void GlobalBoardLock::lock_write() {

    board_mutex.lock();
}

void GlobalBoardLock::unlock_write() {

    board_mutex.unlock();
}
