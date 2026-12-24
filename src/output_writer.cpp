#include "output_writer.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <locale>

void write_results_csv(
    const std::string& path,
    const std::vector<Result>& results
) {

    std::ofstream file(path);

    if (!file.is_open()) {

        throw std::runtime_error(
            "Cannot create results file: " + path
        );
    }

    file.imbue(std::locale::classic());

    file << "id,user,accepted,cpu,mem,gpu,"
         << "worker,queue_ms,resource_ms,"
         << "run_ms,total_ms,commit_wait_ms\n";

    file << std::fixed
         << std::setprecision(6);

    for (const Result& result : results) {

        file
            << result.id << ","
            << result.user << ","
            << (result.accepted ? 1 : 0) << ","
            << result.cpu << ","
            << result.mem << ","
            << result.gpu << ","
            << result.worker << ","
            << result.queue_ms << ","
            << result.resource_ms << ","
            << result.run_ms << ","
            << result.total_ms << ","
            << result.commit_wait_ms << "\n";
    }

    file.close();

    if (!file) {

        throw std::runtime_error(
            "Error writing results file: " + path
        );
    }
}


void write_summary_csv(
    const std::string& path,
    const Summary& summary
) {

    std::ofstream file(path);

    if (!file.is_open()) {

        throw std::runtime_error(
            "Cannot create summary file: " + path
        );
    }

    file.imbue(std::locale::classic());

    file << "input,rejected,completed,accepted,"
         << "bad_reads,reads,elapsed_ms,"
         << "full_elapsed_ms,throughput,"
         << "mean_queue_ms,mean_resource_ms,"
         << "mean_commit_wait_ms,workers,queue,"
         << "slots,cpu,mem,gpu,mode,board\n";

    file << std::fixed
         << std::setprecision(6);

    file
        << summary.input << ","
        << summary.rejected << ","
        << summary.completed << ","
        << summary.accepted << ","
        << summary.bad_reads << ","
        << summary.reads << ","
        << summary.elapsed_ms << ","
        << summary.full_elapsed_ms << ","
        << summary.throughput << ","
        << summary.mean_queue_ms << ","
        << summary.mean_resource_ms << ","
        << summary.mean_commit_wait_ms << ","
        << summary.workers << ","
        << summary.queue << ","
        << summary.slots << ","
        << summary.cpu << ","
        << summary.mem << ","
        << summary.gpu << ","
        << summary.mode << ","
        << summary.board << "\n";

    file.close();

    if (!file) {

        throw std::runtime_error(
            "Error writing summary file: " + path
        );
    }
}
