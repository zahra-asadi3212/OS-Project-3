#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP

struct Submission {

    int id = -1;

    int user = 0;

    int cpu = 0;

    int mem = 0;

    int gpu = 0;

    int duration_ms = 0;

    bool accepted = false;

    bool is_stop_signal() const {
        return id == -1;
    }
};

#endif
