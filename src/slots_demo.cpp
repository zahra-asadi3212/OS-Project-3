#include "slots_demo.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <semaphore>
#include <atomic>
#include <chrono>
#include <syncstream>
#include <stdexcept>

void run_slots_demo() {

    constexpr int WORKERS = 8;
    constexpr int SLOTS = 3;

    std::counting_semaphore<SLOTS> slots(SLOTS);

    std::atomic<int> active{0};
    std::atomic<int> max_active{0};
    std::atomic<int> completed{0};

    std::vector<std::thread> workers;

    for (int i = 0; i < WORKERS; i++) {

        workers.emplace_back([&, i]() {

            // Acquire a judging slot
            slots.acquire();

            int current = active.fetch_add(1) + 1;

            // Update maximum active workers
            int previous = max_active.load();

            while (current > previous &&
                   !max_active.compare_exchange_weak(
                       previous, current)) {
            }

            std::osyncstream(std::cout)
                << "Worker " << i
                << " started. Active=" << current
                << "\n";

            // Simulate judging
            std::this_thread::sleep_for(
                std::chrono::milliseconds(200)
            );

            int remaining = active.fetch_sub(1) - 1;

            std::osyncstream(std::cout)
                << "Worker " << i
                << " finished. Active=" << remaining
                << "\n";

            completed.fetch_add(1);

            // Release the judging slot
            slots.release();
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    bool passed =
        max_active.load() <= SLOTS &&
        completed.load() == WORKERS &&
        active.load() == 0;

    std::cout << "\nTotal workers: "
              << WORKERS << "\n";

    std::cout << "Available slots: "
              << SLOTS << "\n";

    std::cout << "Maximum active workers: "
              << max_active.load() << "\n";

    std::cout << "Completed jobs: "
              << completed.load() << "\n";

    std::cout << "Test result: "
              << (passed ? "PASS" : "FAIL")
              << "\n";

    if (!passed) {
        throw std::runtime_error("Slots test failed");
    }
}
