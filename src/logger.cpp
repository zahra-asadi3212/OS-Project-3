#include "logger.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>

Logger::Logger(
    Clock::time_point start
)
    : start_time(start) {}


void Logger::log(
    std::string_view event,
    int id,
    int thread,
    int a,
    int b,
    int c
) noexcept {

    try {

        std::lock_guard<std::mutex>
            lock(logger_mutex);

        if (failed.load(
                std::memory_order_relaxed)) {

            return;
        }

        auto now = Clock::now();

        double time_ms =
            std::chrono::duration<double, std::milli>(
                now - start_time
            ).count();

        events.push_back({
            time_ms,
            std::string(event),
            id,
            thread,
            a,
            b,
            c
        });

    } catch (...) {

        failed.store(
            true,
            std::memory_order_relaxed
        );
    }
}


bool Logger::has_failed() const noexcept {

    return failed.load(
        std::memory_order_relaxed
    );
}


void Logger::write_csv(
    const std::string& path
) {

    std::lock_guard<std::mutex>
        lock(logger_mutex);

    if (has_failed()) {

        throw std::runtime_error(
            "Event logging failed; output is incomplete"
        );
    }

    std::ofstream file(path);

    if (!file.is_open()) {

        throw std::runtime_error(
            "Cannot create event file: " + path
        );
    }

    file << "time_ms,event,id,thread,a,b,c\n";

    file << std::fixed
         << std::setprecision(3);

    for (const Event& e : events) {

        file
            << e.time_ms << ","
            << e.event << ","
            << e.id << ","
            << e.thread << ","
            << e.a << ","
            << e.b << ","
            << e.c << "\n";
    }

    file.close();

    if (!file) {

        throw std::runtime_error(
            "Error writing event file: " + path
        );
    }
}


void Logger::set_start_time(
    Clock::time_point start
) {

    std::lock_guard<std::mutex>
        lock(logger_mutex);

    if (!events.empty() || has_failed()) {

        throw std::logic_error(
            "Cannot reset logger after logging has started"
        );
    }

    start_time = start;
}
