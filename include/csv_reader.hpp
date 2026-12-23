#ifndef CSV_READER_HPP
#define CSV_READER_HPP

#include <string>
#include <vector>

#include "submission.hpp"

std::vector<Submission> read_csv(
    const std::string& path
);

#endif
