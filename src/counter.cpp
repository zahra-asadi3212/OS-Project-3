#include "counter.hpp"

#include <iostream>
#include <atomic>
#include <thread>
#include <mutex>
#include <barrier>

constexpr int ITERATIONS = 1000;

// Version 1: Broken
int run_broken() {
    std::atomic<int> counter{0};
    std::barrier sync(2);

    auto task = [&]() {
        for (int i = 0; i < ITERATIONS; i++) {

            int value = counter.load(std::memory_order_relaxed);

            sync.arrive_and_wait();

            counter.store(value + 1, std::memory_order_relaxed);

            sync.arrive_and_wait();
        }
    };

    std::thread t1(task);
    std::thread t2(task);

    t1.join();
    t2.join();

    return counter.load();
}

// Version 2: Fixed
int run_fixed() {
    int counter = 0;
    std::mutex m;

    auto task = [&]() {
        for (int i = 0; i < ITERATIONS; i++) {

            std::lock_guard<std::mutex> lock(m);

            counter++;
        }
    };

    std::thread t1(task);
    std::thread t2(task);

    t1.join();
    t2.join();

    return counter;
}

// Version 3: FetchAdd
int run_fetch_add() {
    std::atomic<int> counter{0};

    auto task = [&]() {
        for (int i = 0; i < ITERATIONS; i++) {
            counter.fetch_add(1, std::memory_order_relaxed);
        }
    };

    std::thread t1(task);
    std::thread t2(task);

    t1.join();
    t2.join();

    return counter.load();
}

void run_counter() {

    int broken = run_broken();
    int fixed = run_fixed();
    int fetch_add = run_fetch_add();

    std::cout << "Expected=2000 "
              << "Broken=" << broken << " "
              << "Fixed=" << fixed << " "
              << "FetchAdd=" << fetch_add
              << std::endl;
}
