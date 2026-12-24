#include "scoreboard_demo.hpp"
#include "scoreboard.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <barrier>
#include <chrono>
#include <stdexcept>
#include <cmath>

static void test_scoreboard(
    const std::string& board_type
) {

    constexpr int WRITERS = 8;
    constexpr int READERS = 6;

    constexpr int RESULTS_PER_WRITER = 100;
    constexpr int READS_PER_READER = 50;

    constexpr int EXPECTED_RESULTS =
        WRITERS * RESULTS_PER_WRITER;

    constexpr int EXPECTED_ACCEPTED =
        EXPECTED_RESULTS / 2;

    constexpr int EXPECTED_READS =
        READERS * READS_PER_READER;

    Scoreboard board(board_type);

    std::vector<std::thread> threads;

    std::atomic<int> inconsistent{0};

    std::barrier start_barrier(
        WRITERS + READERS
    );

    // Create writers.

    for (int i = 0; i < WRITERS; i++) {

        threads.emplace_back([&, i]() {

            start_barrier.arrive_and_wait();

            for (int j = 1;
                 j <= RESULTS_PER_WRITER;
                 j++) {

                Result result;

                result.id =
                    i * RESULTS_PER_WRITER + j;

                result.user = i + 1;

                result.accepted =
                    result.id % 2 == 0;

                result.cpu = 1;
                result.mem = 2;
                result.gpu = 0;

                result.worker = i;

                board.commit(result);
            }
        });
    }

    // Create readers.

    for (int i = 0; i < READERS; i++) {

        threads.emplace_back([&]() {

            start_barrier.arrive_and_wait();

            for (int j = 0;
                 j < READS_PER_READER;
                 j++) {

                Snapshot snapshot =
                    board.read_snapshot(3);

                if (!snapshot.consistent) {

                    inconsistent++;
                }

                std::this_thread::sleep_for(
                    std::chrono::milliseconds(2)
                );
            }
        });
    }

    // Wait for all threads.

    for (auto& thread : threads) {

        thread.join();
    }

    auto results = board.get_results();

    Snapshot final_snapshot =
        board.read_snapshot(0);

    std::vector<int> seen(
        EXPECTED_RESULTS + 1,
        0
    );

    bool valid_ids = true;

    bool valid_times = true;

    bool valid_results = true;

    std::size_t actual_accepted = 0;

    double total_commit_wait = 0.0;

    for (const Result& result : results) {

        if (result.id < 1 ||
            result.id > EXPECTED_RESULTS) {

            valid_ids = false;

        } else {

            seen[result.id]++;

            if (result.accepted !=
                (result.id % 2 == 0)) {

                valid_results = false;
            }
        }

        if (result.accepted) {

            actual_accepted++;
        }

        if (!std::isfinite(result.commit_wait_ms) ||
            result.commit_wait_ms < 0.0) {

            valid_times = false;
        }

        total_commit_wait +=
            result.commit_wait_ms;
    }

    for (int id = 1;
         id <= EXPECTED_RESULTS;
         id++) {

        if (seen[id] != 1) {

            valid_ids = false;
        }
    }

    bool passed =
        results.size() == EXPECTED_RESULTS &&
        final_snapshot.completed ==
            EXPECTED_RESULTS &&
        final_snapshot.accepted ==
            EXPECTED_ACCEPTED &&
        actual_accepted ==
            EXPECTED_ACCEPTED &&
        board.get_reads() ==
            EXPECTED_READS + 1 &&
        board.get_bad_reads() == 0 &&
        inconsistent == 0 &&
        final_snapshot.consistent &&
        valid_ids &&
        valid_times &&
        valid_results;

    double mean_commit_wait =
        results.empty()
        ? 0.0
        : total_commit_wait / results.size();

    std::cout
        << "\n===== Scoreboard Test: "
        << board_type << " =====\n"

        << "Expected results: "
        << EXPECTED_RESULTS << "\n"

        << "Actual results: "
        << results.size() << "\n"

        << "Completed: "
        << final_snapshot.completed << "\n"

        << "Accepted: "
        << final_snapshot.accepted << "\n"

        << "Actual accepted: "
        << actual_accepted << "\n"

        << "Total reads: "
        << board.get_reads() << "\n"

        << "Bad reads: "
        << board.get_bad_reads() << "\n"

        << "Unique and complete IDs: "
        << (valid_ids ? "PASS" : "FAIL")
        << "\n"

        << "Correct accepted values: "
        << (valid_results ? "PASS" : "FAIL")
        << "\n"

        << "Valid commit times: "
        << (valid_times ? "PASS" : "FAIL")
        << "\n"

        << "Mean commit wait: "
        << mean_commit_wait << " ms\n"

        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            "Scoreboard test failed: "
            + board_type
        );
    }
}

void run_scoreboard_demo() {

    test_scoreboard("global");

    test_scoreboard("rw");

    std::cout
        << "\nAll scoreboard tests passed!\n";
}
