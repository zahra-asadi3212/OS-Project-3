#include "reader.hpp"

#include <chrono>
#include <thread>

void run_reader(
    int reader_id,
    int read_ms,
    Scoreboard& scoreboard,
    const std::atomic<bool>& stop_readers
) {

    while (!stop_readers.load()) {

        scoreboard.read_snapshot(
            read_ms,
            reader_id
        );

        std::this_thread::sleep_for(
            std::chrono::milliseconds(2)
        );
    }
}
