#include "resource_logger_demo.hpp"
#include "resource_manager.hpp"
#include "logger.hpp"

#include <thread>
#include <vector>
#include <barrier>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>

void run_resource_logger_demo() {

    std::filesystem::create_directories(
        "runs/resource_logger_test"
    );

    Logger logger(Logger::Clock::now());

    ResourceManager manager(
        8, 16, 2, &logger
    );

    std::vector<Submission> jobs = {

        {1, 1, 3, 4, 0, 200, true},

        {2, 2, 2, 6, 1, 200, true},

        {3, 3, 2, 6, 1, 200, true},

        {4, 4, 1, 2, 1, 200, true}
    };

    std::barrier start_barrier(4);

    std::vector<std::thread> workers;

    for (int i = 0; i < 4; i++) {

        workers.emplace_back([&, i]() {

            const Submission& job = jobs[i];

            start_barrier.arrive_and_wait();

            manager.acquire(job, i);

            std::this_thread::sleep_for(
                std::chrono::milliseconds(
                    job.duration_ms
                )
            );

            manager.release(job, i);
        });
    }

    for (auto& worker : workers) {

        worker.join();
    }

    Resources final_resources =
        manager.get_available();

    logger.write_csv(
        "runs/resource_logger_test/events.csv"
    );

    bool passed =
        final_resources.cpu == 8 &&
        final_resources.mem == 16 &&
        final_resources.gpu == 2;

    std::cout
        << "\n===== Resource Logger Test =====\n"

        << "Expected jobs: 4\n"

        << "Expected acquire events: 4\n"

        << "Expected release events: 4\n"

        << "Expected total events: 8\n"

        << "Final CPU: "
        << final_resources.cpu << "\n"

        << "Final MEM: "
        << final_resources.mem << "\n"

        << "Final GPU: "
        << final_resources.gpu << "\n"

        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            "Resources were not fully restored"
        );
    }
}
