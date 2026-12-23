#include <iostream>
#include <string>

#include "counter.hpp"

int main(int argc, char* argv[]) {

    if (argc > 1 && std::string(argv[1]) == "counter") {
        run_counter();
        return 0;
    }

    std::cout << "MiniJudge Project Started!" << std::endl;

    return 0;
}
