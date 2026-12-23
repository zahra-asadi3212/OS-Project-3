#include "cli.hpp"

#include <string>
#include <stdexcept>
#include <charconv>

// Convert argument to integer
static int parse_number(
    const std::string& value
) {

    int number = 0;

    auto result = std::from_chars(
        value.data(),
        value.data() + value.size(),
        number
    );

    if (result.ec != std::errc{} ||
        result.ptr != value.data() + value.size()) {

        throw std::runtime_error(
            "Invalid number: " + value
        );
    }

    return number;
}

Config parse_arguments(int argc, char* argv[]) {

    Config config;

    for (int i = 1; i < argc; i += 2) {

        std::string key = argv[i];

        if (i + 1 >= argc) {

            throw std::runtime_error(
                "Missing value for " + key
            );
        }

        std::string value = argv[i + 1];

        if (key == "--input") {
            config.input_path = value;
        }

        else if (key == "--out") {
            config.output_dir = value;
        }

        else if (key == "--mode") {
            config.mode = value;
        }

        else if (key == "--board") {
            config.board = value;
        }

        else if (key == "--producers") {
            config.producers = parse_number(value);
        }

        else if (key == "--workers") {
            config.workers = parse_number(value);
        }

        else if (key == "--queue") {
            config.queue_capacity = parse_number(value);
        }

        else if (key == "--slots") {
            config.slots = parse_number(value);
        }

        else if (key == "--readers") {
            config.readers = parse_number(value);
        }

        else if (key == "--read-ms") {
            config.read_ms = parse_number(value);
        }

        else if (key == "--cpu") {
            config.cpu_capacity = parse_number(value);
        }

        else if (key == "--mem") {
            config.mem_capacity = parse_number(value);
        }

        else if (key == "--gpu") {
            config.gpu_capacity = parse_number(value);
        }

        else {
            throw std::runtime_error(
                "Unknown argument: " + key
            );
        }
    }

    // Validate execution modes

    if (config.mode != "slots" &&
        config.mode != "multi") {

        throw std::runtime_error(
            "Mode must be slots or multi"
        );
    }

    if (config.board != "global" &&
        config.board != "rw") {

        throw std::runtime_error(
            "Board must be global or rw"
        );
    }

    // Validate positive parameters

    if (config.producers <= 0 ||
        config.workers <= 0 ||
        config.queue_capacity <= 0 ||
        config.slots <= 0 ||
        config.cpu_capacity <= 0 ||
        config.mem_capacity <= 0) {

        throw std::runtime_error(
            "Required parameters must be positive"
        );
    }

    // Validate non-negative parameters

    if (config.readers < 0 ||
        config.read_ms < 0 ||
        config.gpu_capacity < 0) {

        throw std::runtime_error(
            "Parameters cannot be negative"
        );
    }

    return config;
}
