#include "submission.hpp"
#include "config.hpp"

#include <iostream>

void run_model_test() {

    Submission s;

    s.id = 1;
    s.user = 2;
    s.cpu = 1;
    s.mem = 2;
    s.gpu = 0;
    s.duration_ms = 20;
    s.accepted = true;

    Config config;

    std::cout << "Submission ID: "
              << s.id << "\n";

    std::cout << "User ID: "
              << s.user << "\n";

    std::cout << "CPU Required: "
              << s.cpu << "\n";

    std::cout << "Memory Required: "
              << s.mem << "\n";

    std::cout << "GPU Required: "
              << s.gpu << "\n";

    std::cout << "Duration: "
              << s.duration_ms << "\n";

    std::cout << "Accepted: "
              << s.accepted << "\n";

    std::cout << "Workers: "
              << config.workers << "\n";

    std::cout << "Mode: "
              << config.mode << "\n";
}
