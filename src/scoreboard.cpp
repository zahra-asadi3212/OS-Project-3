#include "scoreboard.hpp"

#include "global_board_lock.hpp"
#include "rw_board_lock.hpp"
#include "board_guard.hpp"

#include <chrono>
#include <thread>
#include <stdexcept>

Scoreboard::Scoreboard(
    const std::string& board_type
) {

    if (board_type == "global") {

        board_lock =
            std::make_unique<GlobalBoardLock>();

    } else if (board_type == "rw") {

        board_lock =
            std::make_unique<RWBoardLock>();

    } else {

        throw std::invalid_argument(
            "Invalid board type"
        );
    }
}

void Scoreboard::commit(Result result) {

    auto request_time =
        std::chrono::steady_clock::now();

    WriteGuard guard(*board_lock);

    auto acquired_time =
        std::chrono::steady_clock::now();

    result.commit_wait_ms =
        std::chrono::duration<double, std::milli>(
            acquired_time - request_time
        ).count();

    results.push_back(result);

    completed++;

    if (result.accepted) {

        accepted++;
    }
}

Snapshot Scoreboard::read_snapshot(
    int read_ms
) {

    if (read_ms < 0) {

        throw std::invalid_argument(
            "Negative read duration"
        );
    }

    ReadGuard guard(*board_lock);

    Snapshot snapshot;

    snapshot.result_count = results.size();

    snapshot.completed = completed;

    snapshot.accepted = accepted;

    for (const Result& result : results) {

        if (result.accepted) {

            snapshot.actual_accepted++;
        }
    }

    snapshot.consistent =
        snapshot.result_count ==
            snapshot.completed &&
        snapshot.actual_accepted ==
            snapshot.accepted;

    std::this_thread::sleep_for(
        std::chrono::milliseconds(read_ms)
    );

    reads.fetch_add(
        1,
        std::memory_order_relaxed
    );

    if (!snapshot.consistent) {

        bad_reads.fetch_add(
            1,
            std::memory_order_relaxed
        );
    }

    return snapshot;
}

std::vector<Result> Scoreboard::get_results() {

    ReadGuard guard(*board_lock);

    return results;
}

std::size_t Scoreboard::get_reads() const {

    return reads.load(
        std::memory_order_relaxed
    );
}

std::size_t Scoreboard::get_bad_reads() const {

    return bad_reads.load(
        std::memory_order_relaxed
    );
}
