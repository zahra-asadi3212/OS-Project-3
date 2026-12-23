#include "csv_reader.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <charconv>

// Convert a string to an integer
static int parse_int(const std::string& value) {

    int number = 0;

    auto result = std::from_chars(
        value.data(),
        value.data() + value.size(),
        number
    );

    if (result.ec != std::errc{} ||
        result.ptr != value.data() + value.size()) {

        throw std::runtime_error(
            "Invalid integer: " + value
        );
    }

    return number;
}

// Split a CSV row into columns
static std::vector<std::string> split_csv(
    const std::string& line
) {

    std::vector<std::string> fields;

    std::stringstream stream(line);

    std::string field;

    while (std::getline(stream, field, ',')) {
        fields.push_back(field);
    }

    if (!line.empty() && line.back() == ',') {
        fields.push_back("");
    }

    return fields;
}

// Read and validate CSV file
std::vector<Submission> read_csv(
    const std::string& path
) {

    std::ifstream file(path);

    if (!file.is_open()) {
        throw std::runtime_error(
            "Cannot open file: " + path
        );
    }

    std::vector<Submission> submissions;

    std::unordered_set<int> used_ids;

    std::string line;

    // Read header
    if (!std::getline(file, line)) {
        throw std::runtime_error(
            "Missing CSV header"
        );
    }

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    const std::string expected_header =
        "id,user,cpu,mem,gpu,duration_ms,accepted";

    if (line != expected_header) {
        throw std::runtime_error(
            "Invalid CSV header"
        );
    }

    int line_number = 1;

    // Read submission rows
    while (std::getline(file, line)) {

        line_number++;

        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        try {

            auto fields = split_csv(line);

            if (fields.size() != 7) {
                throw std::runtime_error(
                    "Expected exactly 7 columns"
                );
            }

            Submission s;

            s.id = parse_int(fields[0]);
            s.user = parse_int(fields[1]);
            s.cpu = parse_int(fields[2]);
            s.mem = parse_int(fields[3]);
            s.gpu = parse_int(fields[4]);
            s.duration_ms = parse_int(fields[5]);

            int accepted = parse_int(fields[6]);

            // Validate values
            if (s.id <= 0 || s.user <= 0) {
                throw std::runtime_error(
                    "ID and user must be positive"
                );
            }

            if (s.cpu < 0 ||
                s.mem < 0 ||
                s.gpu < 0 ||
                s.duration_ms < 0) {

                throw std::runtime_error(
                    "Negative resource or duration"
                );
            }

            if (accepted != 0 && accepted != 1) {
                throw std::runtime_error(
                    "Accepted must be 0 or 1"
                );
            }

            s.accepted = (accepted == 1);

            // Check duplicate IDs
            if (!used_ids.insert(s.id).second) {
                throw std::runtime_error(
                    "Duplicate submission ID"
                );
            }

            submissions.push_back(s);

        } catch (const std::exception& e) {

            throw std::runtime_error(
                "Line " +
                std::to_string(line_number) +
                ": " + e.what()
            );
        }
    }

    if (file.bad()) {
        throw std::runtime_error(
            "Error while reading CSV file"
        );
    }

    return submissions;
}
