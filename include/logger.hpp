#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>
#include <vector>
#include <mutex>
#include <chrono>

struct Event {

    double time_ms;

    std::string event;

    int id;
    int thread;

    int a;
    int b;
    int c;
};

class Logger {

public:

    using Clock = std::chrono::steady_clock;

    explicit Logger(Clock::time_point start);

    void log(
        const std::string& event,
        int id,
        int thread,
        int a = 0,
        int b = 0,
        int c = 0
    );

    void write_csv(const std::string& path);

private:

    const Clock::time_point start_time;

    std::mutex logger_mutex;

    std::vector<Event> events;
};

#endif
