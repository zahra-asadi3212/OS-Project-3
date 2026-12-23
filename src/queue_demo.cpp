#include "bounded_queue.hpp"
#include "queue_demo.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <atomic>

constexpr int WORKERS = 3;
constexpr int PRODUCERS = 2;
constexpr int JOBS_PER_PRODUCER = 8;

constexpr int STOP_SIGNAL = -1;

void run_queue_demo() {

    BoundedQueue<int> queue(4);

    std::atomic<int> processed{0};

    std::vector<std::thread> workers;
    std::vector<std::thread> producers;

    // 1. Create Workers
    for (int i = 0; i < WORKERS; i++) {

        workers.emplace_back([&, i]() {

            while (true) {

                int job = queue.pop();

                // Stop signal
                if (job == STOP_SIGNAL) {
                    std::cout << "Worker "
                              << i
                              << " stopped."
                              << std::endl;
                    break;
                }

                processed.fetch_add(
                    1,
                    std::memory_order_relaxed
                );

                std::cout << "Worker "
                          << i
                          << " processed job "
                          << job
                          << std::endl;
            }
        });
    }

    // 2. Create Producers
    for (int i = 0; i < PRODUCERS; i++) {

        producers.emplace_back([&, i]() {

            for (int j = 1; j <= JOBS_PER_PRODUCER; j++) {

                int job = i * JOBS_PER_PRODUCER + j;

                queue.push(job);

                std::cout << "Producer "
                          << i
                          << " submitted job "
                          << job
                          << std::endl;
            }
        });
    }

    // 3. Wait for all Producers
    for (auto& producer : producers) {
        producer.join();
    }

    std::cout << "All producers finished."
              << std::endl;

    // 4. Send one stop signal per Worker
    for (int i = 0; i < WORKERS; i++) {
        queue.push(STOP_SIGNAL);
    }

    // 5. Wait for all Workers
    for (auto& worker : workers) {
        worker.join();
    }

    // 6. Final result
    std::cout << "\nQueue test completed!"
              << std::endl;

    std::cout << "Expected jobs: "
              << PRODUCERS * JOBS_PER_PRODUCER
              << std::endl;

    std::cout << "Processed jobs: "
              << processed.load()
              << std::endl;
}
