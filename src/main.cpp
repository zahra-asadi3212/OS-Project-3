#include <iostream>
#include <string>
#include "slots_demo.hpp"
#include "counter.hpp"
#include "queue_demo.hpp"

int main(int argc, char* argv[]) {

    if (argc > 1) {

        std::string mode = argv[1];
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
