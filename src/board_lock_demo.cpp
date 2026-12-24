#include "board_lock_demo.hpp"
#include "global_board_lock.hpp"
#include "rw_board_lock.hpp"
#include <semaphore>
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <barrier>
#include <stdexcept>
#include <string>

static void test_board_lock(
    BoardLock& board,
    const std::string& name
) {

    constexpr int READERS = 6;
    constexpr int WRITERS = 4;

    constexpr int READ_ITERATIONS = 20;
    constexpr int WRITE_ITERATIONS = 100;

    std::atomic<int> active_readers{0};
    std::atomic<int> active_writers{0};

    std::atomic<int> max_readers{0};

    std::atomic<int> total_reads{0};
    std::atomic<int> total_writes{0};

    std::atomic<int> violations{0};

    std::atomic<int> shared_value{0};

    std::mutex test_mutex;

    std::vector<std::thread> threads;

    std::barrier start_barrier(
        READERS + WRITERS
    );

    for (int i = 0; i < READERS; i++) {

        threads.emplace_back([&]() {

            start_barrier.arrive_and_wait();

            for (int j = 0;
                 j < READ_ITERATIONS;
                 j++) {

                board.lock_read();

                {
                    std::lock_guard<std::mutex>
                        lock(test_mutex);

                    int current =
                        ++active_readers;

                    if (current > max_readers) {
                        max_readers = current;
                    }

                    if (active_writers != 0) {
                        violations++;
                    }
                }

                int before = shared_value.load();

                std::this_thread::sleep_for(
                    std::chrono::milliseconds(3)
                );

                int after = shared_value.load();

                if (before != after) {
                    violations++;
                }

                total_reads++;

                {
                    std::lock_guard<std::mutex>
                        lock(test_mutex);

                    active_readers--;
                }

                board.unlock_read();

                std::this_thread::sleep_for(
                    std::chrono::milliseconds(2)
                );
            }
        });
    }

    for (int i = 0; i < WRITERS; i++) {

        threads.emplace_back([&]() {

            start_barrier.arrive_and_wait();

            for (int j = 0;
                 j < WRITE_ITERATIONS;
                 j++) {

                board.lock_write();

                {
                    std::lock_guard<std::mutex>
                        lock(test_mutex);

                    active_writers++;

                    if (active_writers != 1 ||
                        active_readers != 0) {

                        violations++;
                    }
                }

                shared_value.store(
                    shared_value.load() + 1
                );

                total_writes++;

                {
                    std::lock_guard<std::mutex>
                        lock(test_mutex);

                    active_writers--;
                }

                board.unlock_write();
            }
        });
    }

    for (auto& thread : threads) {

        thread.join();
    }

    bool passed =
        violations == 0 &&
        total_reads ==
            READERS * READ_ITERATIONS &&
        total_writes ==
            WRITERS * WRITE_ITERATIONS &&
        shared_value ==
            WRITERS * WRITE_ITERATIONS &&
        active_readers == 0 &&
        active_writers == 0 &&
        max_readers >= 1 &&
        max_readers <= READERS;

    if (name == "Global") {

        passed = passed && max_readers == 1;
    }

    std::cout
        << "\n===== " << name
        << " Lock Test =====\n"
        << "Total reads: "
        << total_reads << "\n"
        << "Total writes: "
        << total_writes << "\n"
        << "Final shared value: "
        << shared_value << "\n"
        << "Max concurrent readers: "
        << max_readers << "\n"
        << "Safety violations: "
        << violations << "\n"
        << "Remaining readers: "
        << active_readers << "\n"
        << "Remaining writers: "
        << active_writers << "\n"
        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            name + " lock test failed"
        );
    }
}

static void test_writer_preference() {

    RWBoardLock board;

    std::atomic<int> order{0};

    int writer_order = 0;
    int reader_order = 0;

    std::binary_semaphore reader_ready(0);

    // Reader 1 enters.
    board.lock_read();

    std::thread writer([&]() {

        board.lock_write();

        writer_order = ++order;

        board.unlock_write();
    });

    // Ensure the writer is waiting.
    board.wait_for_waiting_writer();

    std::thread reader([&]() {

        reader_ready.release();

        board.lock_read();

        reader_order = ++order;

        board.unlock_read();
    });

    reader_ready.acquire();

    // Reader 1 exits.
    board.unlock_read();

    writer.join();
    reader.join();

    bool passed =
        writer_order == 1 &&
        reader_order == 2;

    std::cout
        << "\n===== Writer Preference Test =====\n"
        << "Writer entry order: "
        << writer_order << "\n"
        << "New reader entry order: "
        << reader_order << "\n"
        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            "Writer preference test failed"
        );
    }
}
void run_board_lock_demo() {

    GlobalBoardLock global_lock;

    RWBoardLock rw_lock;

    test_board_lock(
        global_lock,
        "Global"
    );

    test_board_lock(
        rw_lock,
        "RW"
    );

    test_writer_preference();

    std::cout
        << "\nAll board lock tests passed!\n";
}
