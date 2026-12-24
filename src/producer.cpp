#include "producer.hpp"

#include <chrono>

void run_producer(
    int producer_id,
    int producer_count,
    const std::vector<Submission>& submissions,
    BoundedQueue<Job>& queue,
    const ResourceManager& resources,
    Logger& logger,
    std::atomic<std::size_t>& rejected
) {

    for (
        std::size_t i =
            static_cast<std::size_t>(producer_id);

        i < submissions.size();

        i += static_cast<std::size_t>(producer_count)
    ) {

        const Submission& submission =
            submissions[i];

        if (!resources.is_possible(submission)) {

            rejected.fetch_add(
                1,
                std::memory_order_relaxed
            );

            logger.log(
                "reject",
                submission.id,
                producer_id
            );

            continue;
        }

        Job job;

        job.submission = submission;

        job.submit_time =
            std::chrono::steady_clock::now();

        logger.log(
            "submit",
            submission.id,
            producer_id
        );

        queue.push(
            job,
            [&](const Job& inserted_job,
                std::size_t queue_size) {

                logger.log(
                    "enqueue",
                    inserted_job.submission.id,
                    producer_id,
                    static_cast<int>(queue_size),
                    0,
                    0
                );
            }
        );
    }
}
