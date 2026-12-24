#include "producer.hpp"
#include "csv_reader.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <set>
#include <filesystem>
#include <stdexcept>

int main() {

    const auto submissions =
        read_csv("workloads/invalid.csv");

    constexpr int PRODUCERS = 4;

    BoundedQueue<Job> queue(4);

    Logger logger(Logger::Clock::now());

    ResourceManager resources(8, 16, 2);

    std::atomic<std::size_t> rejected{0};

    std::vector<std::thread> producers;

    for (int i = 0; i < PRODUCERS; i++) {

        producers.emplace_back([&, i]() {

            run_producer(
                i,
                PRODUCERS,
                submissions,
                queue,
                resources,
                logger,
                rejected
            );
        });
    }

    for (auto& producer : producers) {

        producer.join();
    }

    const std::size_t queued = queue.size();

    std::set<int> queued_ids;

    for (std::size_t i = 0; i < queued; i++) {

        Job job = queue.pop();

        queued_ids.insert(
            job.submission.id
        );
    }

    const std::set<int> expected_ids{4, 5};

    bool passed =
        submissions.size() == 5 &&
        rejected.load() == 3 &&
        queued == 2 &&
        queued_ids == expected_ids &&
        queue.size() == 0;

    std::filesystem::create_directories(
        "runs/producer_test"
    );

    logger.write_csv(
        "runs/producer_test/events.csv"
    );

    std::cout
        << "===== Producer Test =====\n"

        << "Input: "
        << submissions.size() << "\n"

        << "Producers: "
        << PRODUCERS << "\n"

        << "Rejected: "
        << rejected.load() << "\n"

        << "Enqueued: "
        << queued << "\n"

        << "Enqueued IDs: ";

    for (int id : queued_ids) {

        std::cout << id << " ";
    }

    std::cout
        << "\nFinal queue size: "
        << queue.size() << "\n"

        << "Result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    return passed ? 0 : 1;
}
