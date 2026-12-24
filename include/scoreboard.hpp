#ifndef SCOREBOARD_HPP
#define SCOREBOARD_HPP

#include "result.hpp"
#include "board_lock.hpp"
#include "logger.hpp"

#include <vector>
#include <atomic>
#include <memory>
#include <string>
#include <cstddef>

struct Snapshot {

    std::size_t result_count = 0;

    std::size_t completed = 0;

    std::size_t accepted = 0;

    std::size_t actual_accepted = 0;

    bool consistent = true;
};


class Scoreboard {

private:

    std::unique_ptr<BoardLock> board_lock;

    std::vector<Result> results;

    std::size_t completed = 0;

    std::size_t accepted = 0;

    std::atomic<std::size_t> reads{0};

    std::atomic<std::size_t> bad_reads{0};

    Logger* logger;

public:

    explicit Scoreboard(
        const std::string& board_type,
        Logger* event_logger = nullptr
    );

    void commit(Result result);

    Snapshot read_snapshot(
        int read_ms,
        int reader = -1
    );

    std::vector<Result> get_results();

    Snapshot get_final_snapshot() const;

    std::size_t get_reads() const;

    std::size_t get_bad_reads() const;
};

#endif
