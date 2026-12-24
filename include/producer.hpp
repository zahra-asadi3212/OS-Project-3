#ifndef PRODUCER_HPP
#define PRODUCER_HPP

#include "submission.hpp"
#include "job.hpp"
#include "bounded_queue.hpp"
#include "resource_manager.hpp"
#include "logger.hpp"

#include <vector>
#include <atomic>
#include <cstddef>

void run_producer(
    int producer_id,
    int producer_count,
    const std::vector<Submission>& submissions,
    BoundedQueue<Job>& queue,
    const ResourceManager& resources,
    Logger& logger,
    std::atomic<std::size_t>& rejected
);

#endif
