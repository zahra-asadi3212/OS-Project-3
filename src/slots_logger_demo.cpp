#include "slots_logger_demo.hpp"
#include "slots_manager.hpp"
#include "logger.hpp"

#include <thread>
#include <vector>
#include <barrier>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>

void run_slots_logger_demo() {

    constexpr int WORKERS = 8;
    constexpr int SLOTS = 3;

    std::filesystem::create_directories(
        "runs/slots_logger_test"
    );

    Logger logger(Logger::Clock::now());

    SlotsManager manager(SLOTS, &logger);

    std::barrier start_barrier(WORKERS);

    std::vector<std::thread> workers;

    for (int i = 0; i < WORKERS; i++) {

        workers.emplace_back([&, i]() {

            int job_id = i + 1;

            start_barrier.arrive_and_wait();

            manager.acquire(job_id, i);

            std::this_thread::sleep_for(
                std::chrono::milliseconds(200)
            );

            manager.release(job_id, i);
        });
    }

    for (auto& worker : workers) {

        worker.join();
    }

    logger.write_csv(
        "runs/slots_logger_test/events.csv"
    );

    int final_active = manager.get_active();

    bool passed = final_active == 0;

    std::cout
        << "\n===== Slots Logger Test =====\n"
        << "Workers: " << WORKERS << "\n"
        << "Slots: " << SLOTS << "\n"
        << "Expected acquire events: 8\n"
        << "Expected release events: 8\n"
        << "Expected total events: 16\n"
        << "Final active slots: "
        << final_active << "\n"
        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            "Slots were not fully released"
        );
    }
}
