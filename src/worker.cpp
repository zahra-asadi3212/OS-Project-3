#include "worker.hpp"

#include <chrono>
#include <thread>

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

void run_worker(
    int worker_id,
    const Config& config,
    BoundedQueue<Job>& queue,
    ResourceManager& resources,
    SlotsManager& slots,
    Scoreboard& scoreboard,
    Logger& logger
) {

    while (true) {

        Clock::time_point dequeue_time;

        auto [job, queue_size] =
            queue.pop_with_size(
                [&](const Job& removed_job,
                    std::size_t size) noexcept {

                    dequeue_time = Clock::now();

                    logger.log(
                        "dequeue",
                        removed_job.submission.id,
                        worker_id,
                        static_cast<int>(size),
                        0,
                        0
                    );
                }
            );

        if (job.is_stop_signal()) {

            break;
        }

        const Submission& submission =
            job.submission;

        logger.log(
            "request",
            submission.id,
            worker_id,
            submission.cpu,
            submission.mem,
            submission.gpu
        );

        if (config.mode == "slots") {

            slots.acquire(
                submission.id,
                worker_id
            );

        } else {

            resources.acquire(
                submission,
                worker_id
            );
        }

        auto run_start = Clock::now();

        logger.log(
            "run_start",
            submission.id,
            worker_id
        );

        std::this_thread::sleep_for(
            std::chrono::milliseconds(
                submission.duration_ms
            )
        );

        auto run_end = Clock::now();

        logger.log(
            "run_end",
            submission.id,
            worker_id
        );

        if (config.mode == "slots") {

            slots.release(
                submission.id,
                worker_id
            );

        } else {

            resources.release(
                submission,
                worker_id
            );
        }

        Result result;

        result.id = submission.id;

        result.user = submission.user;

        result.accepted = submission.accepted;

        result.cpu = submission.cpu;

        result.mem = submission.mem;

        result.gpu = submission.gpu;

        result.worker = worker_id;

        result.queue_ms = milliseconds(
            job.submit_time,
            dequeue_time
        );

        result.resource_ms = milliseconds(
            dequeue_time,
            run_start
        );

        result.run_ms = milliseconds(
            run_start,
            run_end
        );

        result.total_ms = milliseconds(
            job.submit_time,
            run_end
        );

        scoreboard.commit(result);
    }
}
