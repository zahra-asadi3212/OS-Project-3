#include "judge.hpp"

#include "csv_reader.hpp"
#include "job.hpp"
#include "summary.hpp"
#include "output_writer.hpp"
#include "bounded_queue.hpp"
#include "resource_manager.hpp"
#include "slots_manager.hpp"
#include "scoreboard.hpp"
#include "logger.hpp"
#include "producer.hpp"
#include "worker.hpp"
#include "reader.hpp"

#include <chrono>
#include <thread>
#include <vector>
#include <atomic>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <iomanip>

namespace {

using Clock = std::chrono::steady_clock;

double milliseconds(
    Clock::time_point start,
    Clock::time_point end
) {

    return std::chrono::duration<double, std::milli>(
        end - start
    ).count();
}

}

void run_judge(const Config& config) {

    // 1. Read input before timing.

    const auto submissions =
        read_csv(config.input_path);

    std::filesystem::create_directories(
        config.output_dir
    );

    // 2. Create shared components.

    BoundedQueue<Job> queue(
        config.queue_capacity
    );

    std::atomic<std::size_t> rejected{0};

    std::atomic<bool> stop_readers{false};

    std::vector<std::thread> producers;

    std::vector<std::thread> workers;

    std::vector<std::thread> readers;

    producers.reserve(config.producers);

    workers.reserve(config.workers);

    readers.reserve(config.readers);

    Logger logger(Clock::time_point{});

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

    // 3. Start timing immediately before creating threads.

    const auto start_time = Clock::now();

    logger.set_start_time(start_time);

    // 4. Start readers.

    for (int i = 0; i < config.readers; i++) {

        readers.emplace_back([&, i]() {

            run_reader(
                i,
                config.read_ms,
                scoreboard,
                stop_readers
            );
        });
    }

    // 5. Start workers.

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

    // 6. Start producers.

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

    // 7. Wait for producers.

    for (auto& producer : producers) {

        producer.join();
    }

    // 8. Send poison pills.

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
                    static_cast<int>(size),
                    0,
                    0
                );
            }
        );
    }

    // 9. Wait for workers.

    for (auto& worker : workers) {

        worker.join();
    }

    const auto workers_end_time =
        Clock::now();

    // 10. Stop readers.

    stop_readers.store(true);

    for (auto& reader : readers) {

        reader.join();
    }

    const auto full_end_time =
        Clock::now();

    // 11. Collect final state.

    const auto results =
        scoreboard.get_results();

    const auto snapshot =
        scoreboard.get_final_snapshot();

    const auto available =
        resources.get_available();

    // 12. Build summary.

    Summary summary;

    summary.input = submissions.size();

    summary.rejected = rejected.load();

    summary.completed = snapshot.completed;

    summary.accepted = snapshot.accepted;

    summary.bad_reads =
        scoreboard.get_bad_reads();

    summary.reads =
        scoreboard.get_reads();

    summary.elapsed_ms = milliseconds(
        start_time,
        workers_end_time
    );

    summary.full_elapsed_ms = milliseconds(
        start_time,
        full_end_time
    );

    summary.workers = config.workers;

    summary.queue = config.queue_capacity;

    summary.slots = config.slots;

    summary.cpu = config.cpu_capacity;

    summary.mem = config.mem_capacity;

    summary.gpu = config.gpu_capacity;

    summary.mode = config.mode;

    summary.board = config.board;

    // 13. Calculate performance metrics.

    double total_queue_ms = 0.0;

    double total_resource_ms = 0.0;

    double total_commit_wait_ms = 0.0;

    for (const Result& result : results) {

        total_queue_ms += result.queue_ms;

        total_resource_ms += result.resource_ms;

        total_commit_wait_ms +=
            result.commit_wait_ms;
    }

    if (summary.completed > 0) {

        const double count =
            static_cast<double>(summary.completed);

        summary.mean_queue_ms =
            total_queue_ms / count;

        summary.mean_resource_ms =
            total_resource_ms / count;

        summary.mean_commit_wait_ms =
            total_commit_wait_ms / count;

        if (summary.elapsed_ms > 0.0) {

            summary.throughput =
                1000.0 * count /
                summary.elapsed_ms;
        }
    }

    // 14. Check final invariants.

    if (
        summary.input !=
            summary.rejected + summary.completed ||

        summary.completed != results.size() ||

        !snapshot.consistent ||

        summary.bad_reads != 0 ||

        queue.size() != 0 ||

        slots.get_active() != 0 ||

        available.cpu != config.cpu_capacity ||

        available.mem != config.mem_capacity ||

        available.gpu != config.gpu_capacity
    ) {

        throw std::logic_error(
            "Final judge invariant violated"
        );
    }

    // 15. Write event output.

    logger.write_csv(
        config.output_dir + "/events.csv"
    );

    write_results_csv(
        config.output_dir + "/results.csv",
        results
    );

    write_summary_csv(
        config.output_dir + "/summary.csv",
        summary
    );

    // 16. Print execution summary.

    std::cout << std::fixed
              << std::setprecision(3);

    std::cout
        << "\n===== MiniJudge Summary =====\n"

        << "Mode: "
        << summary.mode << "\n"

        << "Board: "
        << summary.board << "\n"

        << "Input: "
        << summary.input << "\n"

        << "Rejected: "
        << summary.rejected << "\n"

        << "Completed: "
        << summary.completed << "\n"

        << "Accepted: "
        << summary.accepted << "\n"

        << "Reads: "
        << summary.reads << "\n"

        << "Bad reads: "
        << summary.bad_reads << "\n"

        << "Elapsed: "
        << summary.elapsed_ms << " ms\n"

        << "Full elapsed: "
        << summary.full_elapsed_ms << " ms\n"

        << "Throughput: "
        << summary.throughput << " jobs/s\n"

        << "Mean queue time: "
        << summary.mean_queue_ms << " ms\n"

        << "Mean resource time: "
        << summary.mean_resource_ms << " ms\n"

        << "Mean commit wait: "
        << summary.mean_commit_wait_ms << " ms\n"

        << "Final queue size: "
        << queue.size() << "\n"

        << "Final active slots: "
        << slots.get_active() << "\n"

        << "Final CPU: "
        << available.cpu << "\n"

        << "Final MEM: "
        << available.mem << "\n"

        << "Final GPU: "
        << available.gpu << "\n"

        << "Output directory: "
        << config.output_dir << "\n"

        << "Final invariants: PASS\n";
}
