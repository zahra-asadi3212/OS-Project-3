#include "reader.hpp"
#include "scoreboard.hpp"
#include "logger.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <barrier>
#include <filesystem>
#include <stdexcept>

void test_readers(const std::string& board) {

    constexpr int READERS = 6;
    constexpr int WRITERS = 8;
    constexpr int RESULTS_PER_WRITER = 100;
    constexpr int READ_MS = 3;

    Logger logger(Logger::Clock::now());

    Scoreboard scoreboard(
        board,
        &logger
    );

    std::atomic<bool> stop_readers{false};

    std::atomic<int> stopped_readers{0};

    std::barrier start_barrier(
        READERS + WRITERS
    );

    std::vector<std::thread> readers;

    std::vector<std::thread> writers;

    for (int i = 0; i < READERS; i++) {

        readers.emplace_back([&, i]() {

            start_barrier.arrive_and_wait();

            run_reader(
                i,
                READ_MS,
                scoreboard,
                stop_readers
            );

            stopped_readers.fetch_add(1);
        });
    }

    for (int i = 0; i < WRITERS; i++) {

        writers.emplace_back([&, i]() {

            start_barrier.arrive_and_wait();

            for (
                int j = 0;
                j < RESULTS_PER_WRITER;
                j++
            ) {

                Result result;

                result.id =
                    i * RESULTS_PER_WRITER + j + 1;

                result.user = i + 1;

                result.worker = i;

                result.accepted =
                    result.id % 2 == 0;

                scoreboard.commit(result);
            }
        });
    }

    // Wait until all writers finish.

    for (auto& writer : writers) {

        writer.join();
    }

    // Request reader shutdown.

    stop_readers.store(true);

    // Wait until all readers finish.

    for (auto& reader : readers) {

        reader.join();
    }

    const auto snapshot =
        scoreboard.get_final_snapshot();

    const auto results =
        scoreboard.get_results();

    const auto reads =
        scoreboard.get_reads();

    const auto bad_reads =
        scoreboard.get_bad_reads();

    bool passed =

        stopped_readers.load() == READERS &&

        snapshot.completed == 800 &&

        snapshot.accepted == 400 &&

        results.size() == 800 &&

        snapshot.consistent &&

        bad_reads == 0;

    std::string output_dir =
        "runs/reader_test/" + board;

    std::filesystem::create_directories(
        output_dir
    );

    logger.write_csv(
        output_dir + "/events.csv"
    );

    std::cout
        << "\n===== Reader Test: "
        << board << " =====\n"

        << "Readers: "
        << READERS << "\n"

        << "Writers: "
        << WRITERS << "\n"

        << "Stopped readers: "
        << stopped_readers.load() << "\n"

        << "Completed: "
        << snapshot.completed << "\n"

        << "Accepted: "
        << snapshot.accepted << "\n"

        << "Total reads: "
        << reads << "\n"

        << "Bad reads: "
        << bad_reads << "\n"

        << "Final snapshot: "
        << (snapshot.consistent ? "PASS" : "FAIL")
        << "\n"

        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            "Reader test failed"
        );
    }
}

int main() {

    test_readers("global");

    test_readers("rw");

    std::cout
        << "\nAll reader tests passed!\n";

    return 0;
}
