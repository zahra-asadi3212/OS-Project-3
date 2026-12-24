#include "worker.hpp"
#include "producer.hpp"
#include "csv_reader.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <set>
#include <cmath>
#include <filesystem>
#include <stdexcept>

void test_workers(const std::string& mode) {

    Config config;

    config.mode = mode;

    config.board = "rw";

    config.queue_capacity = 1;

    config.producers = 4;

    config.workers = 8;

    const auto submissions =
        read_csv("workloads/invalid.csv");

    Logger logger(Logger::Clock::now());

    BoundedQueue<Job> queue(
        config.queue_capacity
    );

    ResourceManager resources(
        config.cpu_capacity,
        config.mem_capacity,
        config.gpu_capacity,
        &logger
    );

    SlotsManager slots(
        config.slots,
        &logger
    );

    Scoreboard scoreboard(
        config.board,
        &logger
    );

    std::atomic<std::size_t> rejected{0};

    std::vector<std::thread> producers;

    std::vector<std::thread> workers;

    // Start workers.

    for (int i = 0; i < config.workers; i++) {

        workers.emplace_back([&, i]() {

            run_worker(
                i,
                config,
                queue,
                resources,
                slots,
                scoreboard,
                logger
            );
        });
    }

    // Start producers.

    for (int i = 0; i < config.producers; i++) {

        producers.emplace_back([&, i]() {

            run_producer(
                i,
                config.producers,
                submissions,
                queue,
                resources,
                logger,
                rejected
            );
        });
    }

    // Wait for all producers.

    for (auto& producer : producers) {

        producer.join();
    }

    // Send one poison pill per worker.

    for (int i = 0; i < config.workers; i++) {

        Job poison;

        queue.push(
            poison,
            [&](const Job& job,
                std::size_t size) noexcept {

                logger.log(
                    "enqueue",
                    job.submission.id,
                    -1,
                    static_cast<int>(size)
                );
            }
        );
    }

    // Wait for all workers.

    for (auto& worker : workers) {

        worker.join();
    }

    const auto results =
        scoreboard.get_results();

    const auto snapshot =
        scoreboard.get_final_snapshot();

    const auto available =
        resources.get_available();

    std::set<int> ids;

    bool valid_times = true;

    bool valid_results = true;

    for (const Result& result : results) {

        ids.insert(result.id);

        const double times[] = {
            result.queue_ms,
            result.resource_ms,
            result.run_ms,
            result.total_ms,
            result.commit_wait_ms
        };

        for (double time : times) {

            if (!std::isfinite(time) || time < 0) {

                valid_times = false;
            }
        }

        double sum =
            result.queue_ms +
            result.resource_ms +
            result.run_ms;

        if (std::abs(result.total_ms - sum) > 0.001) {

            valid_times = false;
        }

        if (
            (result.id == 4 && result.accepted) ||
            (result.id == 5 && !result.accepted)
        ) {

            valid_results = false;
        }

        if (
            result.worker < 0 ||
            result.worker >= config.workers
        ) {

            valid_results = false;
        }

        std::cout
            << "Job " << result.id
            << " | Worker " << result.worker
            << " | Queue: " << result.queue_ms
            << " | Resource: " << result.resource_ms
            << " | Run: " << result.run_ms
            << " | Total: " << result.total_ms
            << " | Commit wait: "
            << result.commit_wait_ms
            << "\n";
    }

    bool passed =

        submissions.size() == 5 &&

        rejected.load() == 3 &&

        results.size() == 2 &&

        ids == std::set<int>{4, 5} &&

        snapshot.completed == 2 &&

        snapshot.accepted == 1 &&

        snapshot.consistent &&

        queue.size() == 0 &&

        slots.get_active() == 0 &&

        available.cpu == config.cpu_capacity &&

        available.mem == config.mem_capacity &&

        available.gpu == config.gpu_capacity &&

        valid_times &&

        valid_results;

    std::string output_dir =
        "runs/worker_test/" + mode;

    std::filesystem::create_directories(
        output_dir
    );

    logger.write_csv(
        output_dir + "/events.csv"
    );

    std::cout
        << "\n===== Worker Test: "
        << mode << " =====\n"

        << "Input: "
        << submissions.size() << "\n"

        << "Rejected: "
        << rejected.load() << "\n"

        << "Completed: "
        << snapshot.completed << "\n"

        << "Accepted: "
        << snapshot.accepted << "\n"

        << "Final queue size: "
        << queue.size() << "\n"

        << "Active slots: "
        << slots.get_active() << "\n"

        << "Final CPU: "
        << available.cpu << "\n"

        << "Final MEM: "
        << available.mem << "\n"

        << "Final GPU: "
        << available.gpu << "\n"

        << "Valid timing values: "
        << (valid_times ? "PASS" : "FAIL")
        << "\n"

        << "Valid results: "
        << (valid_results ? "PASS" : "FAIL")
        << "\n"

        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n\n";

    if (!passed) {

        throw std::runtime_error(
            "Worker test failed"
        );
    }
}

int main() {

    test_workers("multi");

    test_workers("slots");

    std::cout
        << "All worker tests passed!\n";

    return 0;
}
