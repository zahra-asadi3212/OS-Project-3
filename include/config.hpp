#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>

struct Config {

    // Input and output
    std::string input_path;

    std::string output_dir = "runs/default";

    // Execution modes
    std::string mode = "slots";

    std::string board = "global";

    // Thread configuration
    int producers = 4;

    int workers = 8;

    int queue_capacity = 4;

    int slots = 3;

    int readers = 3;

    int read_ms = 3;

    // Resource capacities
    int cpu_capacity = 8;

    int mem_capacity = 16;

    int gpu_capacity = 2;
};

#endif
