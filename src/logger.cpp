#include "logger.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>

Logger::Logger(Clock::time_point start)
    : start_time(start) {
}

void Logger::log(
    const std::string& event,
    int id,
    int thread,
    int a,
    int b,
    int c
) {

    std::lock_guard<std::mutex>
        lock(logger_mutex);

    auto now = Clock::now();

    double time_ms =
        std::chrono::duration<double, std::milli>(
            now - start_time
        ).count();

    events.push_back({
        time_ms,
        event,
        id,
        thread,
        a,
        b,
        c
    });
}

void Logger::write_csv(
    const std::string& path
) {

    std::lock_guard<std::mutex>
        lock(logger_mutex);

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

        file << e.time_ms << ","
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
