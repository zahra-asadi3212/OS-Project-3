#include "judge.hpp"

#include <iostream>
#include <string>

int main() {

    for (const std::string mode :
         {"multi", "slots"}) {

        for (const std::string board :
             {"global", "rw"}) {

            Config config;

            config.input_path =
                "workloads/invalid.csv";

            config.output_dir =
                "runs/judge_test/" +
                mode + "_" + board;

            config.mode = mode;

            config.board = board;

            config.queue_capacity = 1;

            std::cout
                << "\nTesting "
                << mode << " / "
                << board << "\n";

            run_judge(config);
        }
    }

    std::cout
        << "\nAll judge smoke tests passed!\n";

    return 0;
}
