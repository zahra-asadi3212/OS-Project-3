import csv
import math
from pathlib import Path

RESULT_HEADER = (
    "id,user,accepted,cpu,mem,gpu,worker,"
    "queue_ms,resource_ms,run_ms,total_ms,"
    "commit_wait_ms"
).split(",")

SUMMARY_HEADER = (
    "input,rejected,completed,accepted,"
    "bad_reads,reads,elapsed_ms,full_elapsed_ms,"
    "throughput,mean_queue_ms,mean_resource_ms,"
    "mean_commit_wait_ms,workers,queue,slots,"
    "cpu,mem,gpu,mode,board"
).split(",")

def require(condition, message):
    if not condition:
        raise AssertionError(message)

def load_csv(path, expected_header):
    with path.open(newline="") as file:
        reader = csv.DictReader(file)

        require(
            reader.fieldnames == expected_header,
            f"Invalid header: {path}"
        )

        return list(reader)

def close(a, b):
    return math.isclose(
        a, b,
        rel_tol=1e-6,
        abs_tol=0.00001
    )

def check_run(directory, mode, board):

    results = load_csv(
        directory / "results.csv",
        RESULT_HEADER
    )

    summaries = load_csv(
        directory / "summary.csv",
        SUMMARY_HEADER
    )

    require(len(summaries) == 1, "Summary row count")

    summary = summaries[0]

    require(len(results) == 2, "Result row count")

    require(
        {int(r["id"]) for r in results} == {4, 5},
        "Incorrect result IDs"
    )

    require(
        int(summary["input"]) == 5,
        "Input count"
    )

    require(
        int(summary["rejected"]) == 3,
        "Rejected count"
    )

    require(
        int(summary["completed"]) == len(results),
        "Completed count"
    )

    require(
        int(summary["accepted"]) == 1,
        "Accepted count"
    )

    require(
        int(summary["bad_reads"]) == 0,
        "Bad reads"
    )

    require(
        summary["mode"] == mode and
        summary["board"] == board,
        "Mode or board mismatch"
    )

    accepted = 0

    for result in results:

        job_id = int(result["id"])

        expected_accepted = int(job_id == 5)

        require(
            int(result["accepted"]) == expected_accepted,
            "Incorrect accepted value"
        )

        accepted += int(result["accepted"])

        require(
            0 <= int(result["worker"]) < 8,
            "Invalid worker ID"
        )

        for field in [
            "queue_ms",
            "resource_ms",
            "run_ms",
            "total_ms",
            "commit_wait_ms"
        ]:
            value = float(result[field])

            require(
                math.isfinite(value) and value >= 0,
                f"Invalid timing: {field}"
            )

        expected_total = (
            float(result["queue_ms"]) +
            float(result["resource_ms"]) +
            float(result["run_ms"])
        )

        require(
            close(
                float(result["total_ms"]),
                expected_total
            ),
            "Total time mismatch"
        )

    require(
        accepted == int(summary["accepted"]),
        "Accepted accounting"
    )

    elapsed = float(summary["elapsed_ms"])

    full_elapsed = float(summary["full_elapsed_ms"])

    require(
        math.isfinite(elapsed) and
        math.isfinite(full_elapsed) and
        full_elapsed >= elapsed > 0,
        "Invalid elapsed times"
    )

    expected_throughput = (
        1000 * len(results) / elapsed
    )

    require(
        close(
            float(summary["throughput"]),
            expected_throughput
        ),
        "Throughput mismatch"
    )

    for field in [
        "queue_ms",
        "resource_ms",
        "commit_wait_ms"
    ]:

        expected_mean = sum(
            float(r[field]) for r in results
        ) / len(results)

        require(
            close(
                float(summary["mean_" + field]),
                expected_mean
            ),
            f"Mean mismatch: {field}"
        )

    print(f"{mode}/{board}: PASS")


for mode in ["multi", "slots"]:

    for board in ["global", "rw"]:

        directory = Path(
            f"runs/judge_test/{mode}_{board}"
        )

        check_run(directory, mode, board)

print("All output file checks passed!")
