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

    std::cout << "MiniJudge Project Started!" << std::endl;

    return 0;
}
