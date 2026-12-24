#include "resource_manager.hpp"

#include <stdexcept>

ResourceManager::ResourceManager(
    int cpu,
    int mem,
    int gpu,
    Logger* event_logger
)
    : total{cpu, mem, gpu},
      available{cpu, mem, gpu},
      logger(event_logger) {

    if (cpu <= 0 ||
        mem <= 0 ||
        gpu < 0) {

        throw std::invalid_argument(
            "Invalid resource capacities"
        );
    }
}

bool ResourceManager::is_possible(
    const Submission& s
) const {

    return s.cpu >= 0 &&
           s.mem >= 0 &&
           s.gpu >= 0 &&
           s.cpu <= total.cpu &&
           s.mem <= total.mem &&
           s.gpu <= total.gpu;
}

bool ResourceManager::fits(
    const Submission& s
) const {

    return s.cpu <= available.cpu &&
           s.mem <= available.mem &&
           s.gpu <= available.gpu;
}

void ResourceManager::log_state(
    const std::string& event,
    int id,
    int worker
) {

    if (logger != nullptr) {

        logger->log(
            event,
            id,
            worker,
            total.cpu - available.cpu,
            total.mem - available.mem,
            total.gpu - available.gpu
        );
    }
}

void ResourceManager::acquire(
    const Submission& s,
    int worker
) {

    if (!is_possible(s)) {

        throw std::invalid_argument(
            "Impossible resource request"
        );
    }

    std::unique_lock<std::mutex>
        lock(resource_mutex);

    resource_cv.wait(lock, [&]() {

        return fits(s);
    });

    available.cpu -= s.cpu;
    available.mem -= s.mem;
    available.gpu -= s.gpu;

    log_state(
        "resource_acquire",
        s.id,
        worker
    );
}

void ResourceManager::release(
    const Submission& s,
    int worker
) {

    {
        std::lock_guard<std::mutex>
            lock(resource_mutex);

        if (!is_possible(s) ||
            s.cpu > total.cpu - available.cpu ||
            s.mem > total.mem - available.mem ||
            s.gpu > total.gpu - available.gpu) {

            throw std::logic_error(
                "Invalid resource release"
            );
        }

        available.cpu += s.cpu;
        available.mem += s.mem;
        available.gpu += s.gpu;

        log_state(
            "resource_release",
            s.id,
            worker
        );
    }

    resource_cv.notify_all();
}

Resources ResourceManager::get_available() {

    std::lock_guard<std::mutex>
        lock(resource_mutex);

    return available;
}
