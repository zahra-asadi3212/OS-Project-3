#ifndef RESULT_HPP
#define RESULT_HPP

struct Result {

    int id = 0;
    int user = 0;

    bool accepted = false;

    int cpu = 0;
    int mem = 0;
    int gpu = 0;

    int worker = 0;

    double queue_ms = 0.0;
    double resource_ms = 0.0;
    double run_ms = 0.0;
    double total_ms = 0.0;
    double commit_wait_ms = 0.0;
};

#endif
