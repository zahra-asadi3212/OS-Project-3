#ifndef RESOURCE_MANAGER_HPP
#define RESOURCE_MANAGER_HPP

#include <mutex>
#include <condition_variable>

#include "submission.hpp"
#include "logger.hpp"

struct Resources {

    int cpu;
    int mem;
    int gpu;
};

class ResourceManager {

private:

    const Resources total;

    Resources available;

    std::mutex resource_mutex;

    std::condition_variable resource_cv;

    Logger* logger;

    bool fits(const Submission& s) const;

    void log_state(
        const std::string& event,
        int id,
        int worker
    );

public:

    ResourceManager(
        int cpu,
        int mem,
        int gpu,
        Logger* event_logger = nullptr
    );

    bool is_possible(
        const Submission& s
    ) const;

    void acquire(
        const Submission& s,
        int worker = -1
    );

    void release(
        const Submission& s,
        int worker = -1
    );

    Resources get_available();
};

#endif
