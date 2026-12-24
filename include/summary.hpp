#ifndef SUMMARY_HPP
#define SUMMARY_HPP

#include <cstddef>
#include <string>

struct Summary {

    std::size_t input = 0;

    std::size_t rejected = 0;

    std::size_t completed = 0;

    std::size_t accepted = 0;

    std::size_t bad_reads = 0;

    std::size_t reads = 0;

    double elapsed_ms = 0.0;

    double full_elapsed_ms = 0.0;

    double throughput = 0.0;

    double mean_queue_ms = 0.0;

    double mean_resource_ms = 0.0;

    double mean_commit_wait_ms = 0.0;

    int workers = 0;

    int queue = 0;

    int slots = 0;

    int cpu = 0;

    int mem = 0;

    int gpu = 0;

    std::string mode;

    std::string board;
};

#endif
