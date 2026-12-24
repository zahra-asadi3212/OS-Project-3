#include "queue_logger_demo.hpp"
#include "bounded_queue.hpp"
#include "logger.hpp"

#include <thread>
#include <vector>
#include <filesystem>
#include <iostream>

void run_queue_logger_demo() {

    constexpr int PRODUCERS = 4;
    constexpr int WORKERS = 8;
    constexpr int CAPACITY = 1;
    constexpr int JOBS_PER_PRODUCER = 25;

    std::filesystem::create_directories(
        "runs/queue_logger_test"
    );

    Logger logger(Logger::Clock::now());

    BoundedQueue<int> queue(CAPACITY);

    std::vector<std::thread> producers;
    std::vector<std::thread> workers;

    // Create workers.

    for (int i = 0; i < WORKERS; i++) {

        workers.emplace_back([&, i]() {

            while (true) {

                auto [job, size] =
                    queue.pop_with_size(

                        [&](const int& item,
                            std::size_t queue_size) {

                            logger.log(
                                "dequeue",
                                item,
                                i,
                                static_cast<int>(
                                    queue_size
                                )
                            );
                        }
                    );

                if (job == -1) {

                    break;
                }
            }
        });
    }

    // Create producers.

    for (int i = 0; i < PRODUCERS; i++) {

        producers.emplace_back([&, i]() {

            for (int j = 1;
                 j <= JOBS_PER_PRODUCER;
                 j++) {

                int job =
                    i * JOBS_PER_PRODUCER + j;

                queue.push(

                    job,

                    [&](const int& item,
                        std::size_t queue_size) {

                        logger.log(
                            "enqueue",
                            item,
                            i,
                            static_cast<int>(
                                queue_size
                            )
                        );
                    }
                );
            }
        });
    }

    // Wait for all producers.

    for (auto& producer : producers) {

        producer.join();
    }

    // Insert one poison pill per worker.

    for (int i = 0; i < WORKERS; i++) {

        queue.push(

            -1,

            [&](const int& item,
                std::size_t queue_size) {

                logger.log(
                    "enqueue",
                    item,
                    -1,
                    static_cast<int>(
                        queue_size
                    )
                );
            }
        );
    }

    // Wait for all workers.

    for (auto& worker : workers) {

        worker.join();
    }

    logger.write_csv(
        "runs/queue_logger_test/events.csv"
    );

    std::cout
        << "\n===== Queue Logger Test =====\n"
        << "Expected jobs: 100\n"
        << "Expected poison pills: 8\n"
        << "Expected events: 216\n"
        << "Final queue size: "
        << queue.size() << "\n"
        << "Output: "
        << "runs/queue_logger_test/events.csv\n";
}
