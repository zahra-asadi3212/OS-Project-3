#include "logger_demo.hpp"
#include "logger.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <barrier>
#include <filesystem>

void run_logger_demo() {

    constexpr int THREADS = 8;

    constexpr int EVENTS_PER_THREAD = 1000;

    std::filesystem::create_directories(
        "runs/logger_test"
    );

    Logger logger(Logger::Clock::now());

    std::vector<std::thread> threads;

    std::barrier start_barrier(THREADS);

    for (int i = 0; i < THREADS; i++) {

        threads.emplace_back([&, i]() {

            start_barrier.arrive_and_wait();

            for (int j = 0;
                 j < EVENTS_PER_THREAD;
                 j++) {

                int id =
                    i * EVENTS_PER_THREAD + j + 1;

                logger.log(
                    "test_event",
                    id,
                    i,
                    j,
                    0,
                    0
                );
            }
        });
    }

    for (auto& thread : threads) {

        thread.join();
    }

    logger.write_csv(
        "runs/logger_test/events.csv"
    );

    std::cout << "===== Logger Test =====\n";

    std::cout
        << "Threads: " << THREADS << "\n"
        << "Events per thread: "
        << EVENTS_PER_THREAD << "\n"
        << "Expected events: "
        << THREADS * EVENTS_PER_THREAD << "\n"
        << "Output: runs/logger_test/events.csv\n";
}
