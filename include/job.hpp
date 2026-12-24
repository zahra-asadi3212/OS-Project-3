#ifndef JOB_HPP
#define JOB_HPP

#include "submission.hpp"

#include <chrono>

struct Job {

    Submission submission;

    std::chrono::steady_clock::time_point
        submit_time{};

    bool is_stop_signal() const {

        return submission.is_stop_signal();
    }
};

#endif
