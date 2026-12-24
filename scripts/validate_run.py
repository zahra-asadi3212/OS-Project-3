import argparse
import csv
import math
from pathlib import Path


INPUT_HEADER = (
    "id,user,cpu,mem,gpu,duration_ms,accepted"
).split(",")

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

        rows = list(reader)

        for row in rows:
            require(
                None not in row and
                all(value is not None
                    for value in row.values()),
                f"Invalid column count: {path}"
            )

        return rows


def close(a, b):
    return math.isclose(
        a,
        b,
        rel_tol=1e-6,
        abs_tol=0.00001
    )


def nonnegative_number(value, name):
    number = float(value)

    require(
        math.isfinite(number) and number >= 0,
        f"Invalid numeric value: {name}"
    )

    return number


def validate_run(input_path, output_dir):

    submissions = load_csv(
        input_path,
        INPUT_HEADER
    )

    results = load_csv(
        output_dir / "results.csv",
        RESULT_HEADER
    )

    summaries = load_csv(
        output_dir / "summary.csv",
        SUMMARY_HEADER
    )

    require(
        len(summaries) == 1,
        "Expected exactly one summary row"
    )

    summary = summaries[0]

    capacities = {
        resource: int(summary[resource])
        for resource in ["cpu", "mem", "gpu"]
    }

    require(
        capacities["cpu"] > 0 and
        capacities["mem"] > 0 and
        capacities["gpu"] >= 0,
        "Invalid resource capacities"
    )

    workers = int(summary["workers"])

    require(
        workers > 0 and
        int(summary["queue"]) > 0 and
        int(summary["slots"]) > 0,
        "Invalid configuration"
    )

    require(
        summary["mode"] in ["multi", "slots"],
        "Invalid mode"
    )

    require(
        summary["board"] in ["global", "rw"],
        "Invalid board type"
    )

    print("CSV headers and configuration: PASS")

    # Classify submissions.

    feasible = {}
    rejected = set()
    seen_input = set()

    for submission in submissions:

        job_id = int(submission["id"])

        require(
            job_id not in seen_input,
            f"Duplicate input ID: {job_id}"
        )

        seen_input.add(job_id)

        possible = all(
            int(submission[resource])
            <= capacities[resource]
            for resource in ["cpu", "mem", "gpu"]
        )

        if possible:
            feasible[job_id] = submission
        else:
            rejected.add(job_id)

    require(
        int(summary["input"]) == len(submissions),
        "Input count mismatch"
    )

    require(
        int(summary["rejected"]) == len(rejected),
        "Rejected count mismatch"
    )

    require(
        int(summary["completed"]) == len(feasible),
        "Completed count mismatch"
    )

    print("Feasible and rejected submissions: PASS")

    # Validate every result.

    seen_results = set()
    accepted = 0

    timing_fields = [
        "queue_ms",
        "resource_ms",
        "run_ms",
        "total_ms",
        "commit_wait_ms"
    ]

    for result in results:

        job_id = int(result["id"])

        require(
            job_id in feasible,
            f"Unexpected result ID: {job_id}"
        )

        require(
            job_id not in seen_results,
            f"Duplicate result ID: {job_id}"
        )

        seen_results.add(job_id)

        original = feasible[job_id]

        for field in [
            "user",
            "accepted",
            "cpu",
            "mem",
            "gpu"
        ]:
            require(
                int(result[field])
                == int(original[field]),
                f"Job {job_id}: incorrect {field}"
            )

        require(
            0 <= int(result["worker"]) < workers,
            f"Job {job_id}: invalid worker"
        )

        times = {
            field: nonnegative_number(
                result[field],
                field
            )
            for field in timing_fields
        }

        require(
            close(
                times["total_ms"],
                times["queue_ms"]
                + times["resource_ms"]
                + times["run_ms"]
            ),
            f"Job {job_id}: total time mismatch"
        )

        require(
            times["run_ms"] + 0.001
            >= int(original["duration_ms"]),
            f"Job {job_id}: judging duration too short"
        )

        accepted += int(result["accepted"])

    require(
        seen_results == set(feasible),
        "Missing feasible submissions"
    )

    print("Exactly-once result accounting: PASS")
    print("Result fields and worker IDs: PASS")
    print("Judging duration and timing values: PASS")

    # Validate summary accounting.

    completed = int(summary["completed"])

    require(
        int(summary["input"])
        == int(summary["rejected"]) + completed,
        "Input accounting invariant violated"
    )

    require(
        completed == len(results),
        "Completed/result count mismatch"
    )

    require(
        int(summary["accepted"]) == accepted,
        "Accepted count mismatch"
    )

    require(
        int(summary["bad_reads"]) == 0,
        "Inconsistent scoreboard reads"
    )

    require(
        int(summary["reads"]) >= 0,
        "Invalid read count"
    )

    print("Summary accounting invariants: PASS")

    # Validate performance metrics.

    elapsed = nonnegative_number(
        summary["elapsed_ms"],
        "elapsed_ms"
    )

    full_elapsed = nonnegative_number(
        summary["full_elapsed_ms"],
        "full_elapsed_ms"
    )

    require(
        full_elapsed >= elapsed,
        "Full elapsed time is too short"
    )

    require(
        completed == 0 or elapsed > 0,
        "Zero elapsed time with completed jobs"
    )

    throughput = (
        1000 * completed / elapsed
        if elapsed > 0
        else 0
    )

    require(
        close(
            nonnegative_number(
                summary["throughput"],
                "throughput"
            ),
            throughput
        ),
        "Throughput mismatch"
    )

    for field in [
        "queue_ms",
        "resource_ms",
        "commit_wait_ms"
    ]:

        expected_mean = (
            sum(float(r[field]) for r in results)
            / completed
            if completed > 0
            else 0
        )

        actual_mean = nonnegative_number(
            summary["mean_" + field],
            "mean_" + field
        )

        require(
            close(actual_mean, expected_mean),
            f"Mean mismatch: {field}"
        )

    print("Elapsed times: PASS")
    print("Throughput calculation: PASS")
    print("Mean timing calculations: PASS")

    print()
    print(f"Input: {len(submissions)}")
    print(f"Rejected: {len(rejected)}")
    print(f"Completed: {completed}")
    print(f"Accepted: {accepted}")
    print(f"Mode: {summary['mode']}")
    print(f"Board: {summary['board']}")

    print()
    print("All result and summary checks passed!")


def main():

    parser = argparse.ArgumentParser()

    parser.add_argument(
        "--input",
        type=Path,
        required=True
    )

    parser.add_argument(
        "--out",
        type=Path,
        required=True
    )

    args = parser.parse_args()

    try:
        validate_run(args.input, args.out)

    except (AssertionError, OSError, ValueError,
            KeyError, TypeError) as error:

        print(f"FAIL: {error}")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
