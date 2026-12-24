#include "scoreboard_logger_demo.hpp"
#include "scoreboard.hpp"
#include "logger.hpp"

#include <thread>
#include <vector>
#include <barrier>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void test_scoreboard_logger(
    const std::string& board_type
) {

    constexpr int WRITERS = 8;
    constexpr int READERS = 6;

    constexpr int WRITES_PER_WRITER = 100;
    constexpr int READS_PER_READER = 50;

    constexpr int EXPECTED_RESULTS =
        WRITERS * WRITES_PER_WRITER;

    constexpr int EXPECTED_READS =
        READERS * READS_PER_READER;

    std::string output_dir =
        "runs/scoreboard_logger_test/" +
        board_type;

    std::filesystem::create_directories(
        output_dir
    );

    Logger logger(Logger::Clock::now());

    Scoreboard scoreboard(
        board_type,
        &logger
    );

    std::barrier start_barrier(
        WRITERS + READERS
    );

    std::vector<std::thread> writers;

    std::vector<std::thread> readers;

    for (int i = 0; i < WRITERS; i++) {

        writers.emplace_back([&, i]() {

            start_barrier.arrive_and_wait();

            for (
                int j = 1;
                j <= WRITES_PER_WRITER;
                j++
            ) {

                Result result;

                result.id =
                    i * WRITES_PER_WRITER + j;

                result.user = i + 1;

                result.worker = i;

                result.cpu = 1;

                result.mem = 2;

                result.gpu = 0;

                result.accepted =
                    result.id % 2 == 0;

                scoreboard.commit(result);
            }
        });
    }

    for (int i = 0; i < READERS; i++) {

        readers.emplace_back([&, i]() {

            start_barrier.arrive_and_wait();

            for (
                int j = 0;
                j < READS_PER_READER;
                j++
            ) {

                scoreboard.read_snapshot(3, i);

                std::this_thread::sleep_for(
                    std::chrono::milliseconds(2)
                );
            }
        });
    }

    for (auto& writer : writers) {

        writer.join();
    }

    for (auto& reader : readers) {

        reader.join();
    }

    Snapshot final_snapshot =
        scoreboard.get_final_snapshot();

    std::vector<Result> results =
        scoreboard.get_results();

    logger.write_csv(
        output_dir + "/events.csv"
    );

    bool passed =

        results.size() == EXPECTED_RESULTS &&

        final_snapshot.completed ==
            EXPECTED_RESULTS &&

        final_snapshot.accepted ==
            EXPECTED_RESULTS / 2 &&

        final_snapshot.consistent &&

        scoreboard.get_reads() ==
            EXPECTED_READS &&

        scoreboard.get_bad_reads() == 0;

    std::cout
        << "\n===== Scoreboard Logger Test: "
        << board_type << " =====\n"

        << "Writers: " << WRITERS << "\n"

        << "Readers: " << READERS << "\n"

        << "Expected results: "
        << EXPECTED_RESULTS << "\n"

        << "Actual results: "
        << results.size() << "\n"

        << "Completed: "
        << final_snapshot.completed << "\n"

        << "Accepted: "
        << final_snapshot.accepted << "\n"

        << "Total reads: "
        << scoreboard.get_reads() << "\n"

        << "Bad reads: "
        << scoreboard.get_bad_reads() << "\n"

        << "Expected events: "
        << (board_type == "global" ? 3000 : 3800)
        << "\n"

        << "Output: "
        << output_dir << "/events.csv\n"

        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            "Scoreboard logger test failed"
        );
    }
}

}

void run_scoreboard_logger_demo() {

    test_scoreboard_logger("global");

    test_scoreboard_logger("rw");

    std::cout
        << "\nAll scoreboard logger tests passed!\n";
}
