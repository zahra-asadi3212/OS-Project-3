#ifndef RESOURCE_MANAGER_HPP
#define RESOURCE_MANAGER_HPP

#include <mutex>
#include <condition_variable>

#include "submission.hpp"

struct Resources {

    int cpu;
    int mem;
    int gpu;
};

class ResourceManager {

private:

    const Resources total;

    Resources available;

    std::mutex resource_mutex;

    std::condition_variable resource_cv;

    bool fits(const Submission& s) const;

public:

    ResourceManager(int cpu, int mem, int gpu);

    bool is_possible(const Submission& s) const;

    void acquire(const Submission& s);

    void release(const Submission& s);

    Resources get_available();

};

#endif
