#ifndef WORKER_HPP
#define WORKER_HPP

#include "config.hpp"
#include "job.hpp"
#include "bounded_queue.hpp"
#include "resource_manager.hpp"
#include "slots_manager.hpp"
#include "scoreboard.hpp"
#include "logger.hpp"

void run_worker(
    int worker_id,
    const Config& config,
    BoundedQueue<Job>& queue,
    ResourceManager& resources,
    SlotsManager& slots,
    Scoreboard& scoreboard,
    Logger& logger
);

#endif
