#include "bounded_queue.hpp"
#include "queue_demo.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <syncstream>
#include <stdexcept>

constexpr int STOP_SIGNAL = -1;

static void test_queue(
    int capacity,
    int producer_count,
    int worker_count,
    int jobs_per_producer
) {

    BoundedQueue<int> queue(capacity);

    const int expected =
        producer_count * jobs_per_producer;

    std::atomic<int> processed{0};
    std::atomic<int> stopped{0};
    std::atomic<bool> valid{true};

    std::vector<int> seen(expected + 1, 0);
    std::mutex seen_mutex;

    std::vector<std::thread> workers;
    std::vector<std::thread> producers;

    std::cout << "\n===== Queue Test =====\n"
              << "Capacity: " << capacity << "\n"
              << "Producers: " << producer_count << "\n"
              << "Workers: " << worker_count << "\n"
              << "Expected jobs: " << expected << "\n";

    // Create workers
    for (int i = 0; i < worker_count; i++) {

        workers.emplace_back([&, i]() {

            while (true) {

                auto [job, queue_size] =
                    queue.pop_with_size();

                if (queue_size >
                    static_cast<std::size_t>(capacity)) {
                    valid.store(false);
                }

                if (job == STOP_SIGNAL) {

                    stopped.fetch_add(1);

                    std::osyncstream(std::cout)
                        << "Worker " << i
                        << " stopped.\n";

                    break;
                }

                {
                    std::lock_guard<std::mutex>
                        lock(seen_mutex);

                    if (job < 1 || job > expected) {
                        valid.store(false);
                    } else {
                        seen[job]++;
                    }
                }

                processed.fetch_add(1);

                std::osyncstream(std::cout)
                    << "DEQUEUE"
                    << " worker=" << i
                    << " job=" << job
                    << " size=" << queue_size
                    << "\n";
            }
        });
    }

    // Create producers
    for (int i = 0; i < producer_count; i++) {

        producers.emplace_back([&, i]() {

            for (int j = 1;
                 j <= jobs_per_producer;
                 j++) {

                int job =
                    i * jobs_per_producer + j;

                auto queue_size = queue.push(job);

                if (queue_size >
                    static_cast<std::size_t>(capacity)) {
                    valid.store(false);
                }

                std::osyncstream(std::cout)
                    << "ENQUEUE"
                    << " producer=" << i
                    << " job=" << job
                    << " size=" << queue_size
                    << "\n";
            }
        });
    }

    // Wait for producers
    for (auto& producer : producers) {
        producer.join();
    }

    // Send stop signals
    for (int i = 0; i < worker_count; i++) {
        queue.push(STOP_SIGNAL);
    }

    // Wait for workers
    for (auto& worker : workers) {
        worker.join();
    }

    // Check for missing or duplicate jobs
    for (int id = 1; id <= expected; id++) {

        if (seen[id] != 1) {
            valid.store(false);
        }
    }

    bool passed =
        processed.load() == expected &&
        stopped.load() == worker_count &&
        queue.size() == 0 &&
        valid.load();

    std::cout << "\nExpected jobs: "
              << expected << "\n";

    std::cout << "Processed jobs: "
              << processed.load() << "\n";

    std::cout << "Stopped workers: "
              << stopped.load() << "\n";

    std::cout << "Final queue size: "
              << queue.size() << "\n";

    std::cout << "Test result: "
              << (passed ? "PASS" : "FAIL")
              << "\n";

    if (!passed) {
        throw std::runtime_error("Queue test failed");
    }
}

void run_queue_demo() {

    test_queue(4, 2, 3, 8);

    test_queue(1, 4, 8, 8);

    test_queue(4, 4, 8, 0);

    std::cout << "\nAll queue tests passed!\n";
}
