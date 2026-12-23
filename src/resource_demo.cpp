#include "resource_demo.hpp"
#include "resource_manager.hpp"

#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <atomic>
#include <syncstream>
#include <stdexcept>
#include <barrier>

static void test_resource_edge_cases() {

    ResourceManager manager(8, 16, 2);

    Submission cpu_invalid =
        {1, 1, 9, 1, 0, 2, true};

    Submission mem_invalid =
        {2, 2, 1, 17, 0, 2, true};

    Submission gpu_invalid =
        {3, 3, 1, 1, 3, 2, true};

    Submission exact =
        {4, 1, 8, 16, 2, 10, true};

    Submission zero =
        {5, 1, 0, 0, 0, 0, true};

    auto check = [](bool condition,
                    const char* name) {

        std::cout << name << ": "
                  << (condition ? "PASS" : "FAIL")
                  << "\n";

        if (!condition) {
            throw std::runtime_error(name);
        }
    };

    std::cout
        << "\n===== Resource Edge Cases =====\n";

    check(
        !manager.is_possible(cpu_invalid),
        "Impossible CPU request"
    );

    check(
        !manager.is_possible(mem_invalid),
        "Impossible MEM request"
    );

    check(
        !manager.is_possible(gpu_invalid),
        "Impossible GPU request"
    );

    // Direct acquisition of impossible request

    bool rejected = false;

    try {
        manager.acquire(cpu_invalid);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, "Reject impossible acquire");

    // Request all available resources

    manager.acquire(exact);

    Resources remaining =
        manager.get_available();

    check(
        remaining.cpu == 0 &&
        remaining.mem == 0 &&
        remaining.gpu == 0,
        "Exact capacity allocation"
    );

    manager.release(exact);

    // Request zero resources

    manager.acquire(zero);
    manager.release(zero);

    remaining = manager.get_available();

    check(
        remaining.cpu == 8 &&
        remaining.mem == 16 &&
        remaining.gpu == 2,
        "Zero resource request"
    );

    // System without GPU

    ResourceManager no_gpu(8, 16, 0);

    Submission gpu_job =
        {6, 1, 1, 2, 1, 10, true};

    Submission cpu_job =
        {7, 1, 1, 2, 0, 10, true};

    check(
        !no_gpu.is_possible(gpu_job),
        "GPU request with zero GPU capacity"
    );

    check(
        no_gpu.is_possible(cpu_job),
        "CPU-only request with zero GPU capacity"
    );

    no_gpu.acquire(cpu_job);
    no_gpu.release(cpu_job);

    Resources final_resources =
        no_gpu.get_available();

    check(
        final_resources.cpu == 8 &&
        final_resources.mem == 16 &&
        final_resources.gpu == 0,
        "All resources restored"
    );

    std::cout
        << "All resource edge tests passed!\n";
}
void run_resource_demo() {

    ResourceManager manager(8, 16, 2);

    std::vector<Submission> jobs = {

        {1, 1, 3, 4, 0, 200, true},

        {2, 2, 2, 6, 1, 200, true},

        {3, 3, 2, 6, 1, 200, true},

        {4, 4, 1, 2, 1, 200, true}
    };

    std::atomic<int> completed{0};

    std::atomic<bool> valid{true};

    std::vector<std::thread> workers;

    std::barrier start_barrier(4);

    for (int i = 0; i < 4; i++) {

        workers.emplace_back([&, i]() {

            const Submission& s = jobs[i];

            start_barrier.arrive_and_wait();

            std::osyncstream(std::cout)
                << "Worker " << i
                << " requesting resources\n";

            auto start =
                std::chrono::steady_clock::now();

            manager.acquire(s);

            auto end =
                std::chrono::steady_clock::now();

            auto wait_ms =
                std::chrono::duration_cast<
                    std::chrono::milliseconds
                >(end - start).count();

            Resources available =
                manager.get_available();

            if (available.cpu < 0 ||
                available.mem < 0 ||
                available.gpu < 0 ||
                available.cpu > 8 ||
                available.mem > 16 ||
                available.gpu > 2) {

                valid.store(false);
            }

            std::osyncstream(std::cout)
                << "Worker " << i
                << " acquired resources"
                << " | Wait=" << wait_ms << "ms"
                << " | Available CPU="
                << available.cpu
                << " MEM=" << available.mem
                << " GPU=" << available.gpu
                << "\n";

            // Simulate judging

            std::this_thread::sleep_for(
                std::chrono::milliseconds(
                    s.duration_ms
                )
            );

            manager.release(s);

            completed.fetch_add(1);

            std::osyncstream(std::cout)
                << "Worker " << i
                << " released resources\n";
        });
    }

    for (auto& worker : workers) {

        worker.join();
    }

    Resources final_resources =
        manager.get_available();

    bool passed =
        completed.load() == 4 &&
        final_resources.cpu == 8 &&
        final_resources.mem == 16 &&
        final_resources.gpu == 2 &&
        valid.load();

    std::cout << "\n===== Resource Test =====\n";

    std::cout
        << "Completed jobs: "
        << completed.load() << "\n"

        << "Final CPU: "
        << final_resources.cpu << "\n"

        << "Final MEM: "
        << final_resources.mem << "\n"

        << "Final GPU: "
        << final_resources.gpu << "\n"

        << "Test result: "
        << (passed ? "PASS" : "FAIL")
        << "\n";

    if (!passed) {

        throw std::runtime_error(
            "Resource test failed"
        );
    }
test_resource_edge_cases();
}
