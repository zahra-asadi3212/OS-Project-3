#ifndef OUTPUT_WRITER_HPP
#define OUTPUT_WRITER_HPP

#include "result.hpp"
#include "summary.hpp"

#include <string>
#include <vector>

void write_results_csv(
    const std::string& path,
    const std::vector<Result>& results
);

void write_summary_csv(
    const std::string& path,
    const Summary& summary
);

#endif
