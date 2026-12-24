#ifndef READER_HPP
#define READER_HPP

#include "scoreboard.hpp"

#include <atomic>

void run_reader(
    int reader_id,
    int read_ms,
    Scoreboard& scoreboard,
    const std::atomic<bool>& stop_readers
);

#endif
