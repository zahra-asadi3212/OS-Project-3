#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>
#include <string_view>
#include <vector>
#include <mutex>
#include <chrono>
#include <atomic>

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

    explicit Logger(
        Clock::time_point start
    );

    void log(
        std::string_view event,
        int id,
        int thread,
        int a = 0,
        int b = 0,
        int c = 0
    ) noexcept;

    void write_csv(
        const std::string& path
    );

    bool has_failed() const noexcept;

    void set_start_time(Clock::time_point start);

private:

    Clock::time_point start_time;

    std::mutex logger_mutex;

    std::vector<Event> events;

    std::atomic<bool> failed{false};
};

#endif
