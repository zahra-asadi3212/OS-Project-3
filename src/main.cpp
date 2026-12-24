#include "slots_logger_demo.hpp"
#include "scoreboard_logger_demo.hpp"
#include "resource_logger_demo.hpp"
#include "queue_logger_demo.hpp"
#include "scoreboard_demo.hpp"
#include "board_lock_demo.hpp"
#include "logger_demo.hpp"
#include "resource_demo.hpp"
#include "cli.hpp"
#include "csv_reader.hpp"
#include <exception>
#include <iostream>
#include <string>
#include "slots_demo.hpp"
#include "counter.hpp"
#include "queue_demo.hpp"
#include "model_test.hpp"

int main(int argc, char* argv[]) {

    if (argc > 1) {

        std::string mode = argv[1];
	if (mode == "scoreboard_logger") {

    run_scoreboard_logger_demo();

    return 0;
}
	if (mode == "slots_logger") {

    run_slots_logger_demo();

    return 0;
}
	if (mode == "resource_logger") {

    run_resource_logger_demo();

    return 0;
}
	if (mode == "queue_logger") {

    run_queue_logger_demo();

    return 0;
}
if (mode == "scoreboard") {

    run_scoreboard_demo();

    return 0;
}
	if (mode == "board") {

    run_board_lock_demo();

    return 0;
}
	if (mode == "logger") {

    run_logger_demo();

    return 0;
}
	if (mode == "resource") {

    run_resource_demo();

    return 0;
}
	if (mode == "csv") {

    if (argc != 3) {

        std::cerr
            << "Usage: ./minijudge csv <file>\n";

        return 1;
    }

    try {

        auto submissions = read_csv(argv[2]);

        std::cout << "CSV loaded successfully!\n";

        std::cout << "Total submissions: "
                  << submissions.size()
                  << "\n";

        for (const auto& s : submissions) {

            std::cout
                << "ID=" << s.id
                << " User=" << s.user
                << " CPU=" << s.cpu
                << " MEM=" << s.mem
                << " GPU=" << s.gpu
                << " Duration=" << s.duration_ms
                << " Accepted=" << s.accepted
                << "\n";
        }

        return 0;

    } catch (const std::exception& e) {

        std::cerr << "Error: "
                  << e.what() << "\n";

        return 1;
    }
}
	if (mode == "model") {
   	 run_model_test();
   	 return 0;
	}
	if (mode == "slots") {
 	   run_slots_demo();
 	   return 0;
	}
        if (mode == "counter") {
            run_counter();
            return 0;
        }

        if (mode == "queue") {
            run_queue_demo();
            return 0;
        }
    }

	try {

    Config config = parse_arguments(argc, argv);

    std::cout << "Configuration loaded!\n";

    std::cout
        << "Input: " << config.input_path << "\n"
        << "Output: " << config.output_dir << "\n"
        << "Mode: " << config.mode << "\n"
        << "Board: " << config.board << "\n"
        << "Producers: " << config.producers << "\n"
        << "Workers: " << config.workers << "\n"
        << "Queue: " << config.queue_capacity << "\n"
        << "Slots: " << config.slots << "\n"
        << "Readers: " << config.readers << "\n"
        << "Read-ms: " << config.read_ms << "\n"
        << "CPU: " << config.cpu_capacity << "\n"
        << "MEM: " << config.mem_capacity << "\n"
        << "GPU: " << config.gpu_capacity << "\n";

    return 0;

} catch (const std::exception& e) {

    std::cerr << "Error: "
              << e.what() << "\n";

    return 1;
}
}
