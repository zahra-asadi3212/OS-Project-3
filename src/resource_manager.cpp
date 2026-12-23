#include "resource_manager.hpp"

#include <stdexcept>

ResourceManager::ResourceManager(
    int cpu,
    int mem,
    int gpu
)
    : total{cpu, mem, gpu},
      available{cpu, mem, gpu} {

    if (cpu <= 0 || mem <= 0 || gpu < 0) {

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

void ResourceManager::acquire(
    const Submission& s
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
}

void ResourceManager::release(
    const Submission& s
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
    }

    resource_cv.notify_all();
}

Resources ResourceManager::get_available() {

    std::lock_guard<std::mutex>
        lock(resource_mutex);

    return available;
}
