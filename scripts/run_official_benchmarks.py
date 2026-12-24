import csv
import statistics
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "minijudge"
VALIDATOR = ROOT / "scripts/validate_all.py"

REPETITIONS = 3
TIMEOUT = 120

CONFIGS = [
    {
        "name": "A_q1",
        "input": "burst.csv",
        "args": ["--queue", "1", "--workers", "8",
                 "--mode", "slots", "--board", "global"],
    },
    *[
        {
            "name": f"A_w{workers}",
            "input": "light.csv",
            "args": ["--mode", "slots", "--board", "global",
                     "--readers", "0", "--queue", "4",
                     "--slots", "3", "--workers", str(workers)],
        }
        for workers in (1, 4, 8)
    ],
    {
        "name": "B_gpu1",
        "input": "gpu_busy.csv",
        "args": ["--mode", "multi", "--board", "global",
                 "--gpu", "1"],
    },
    {
        "name": "B_gpu2",
        "input": "gpu_busy.csv",
        "args": ["--mode", "multi", "--board", "global",
                 "--gpu", "2"],
    },
    {
        "name": "B_cpu16",
        "input": "gpu_busy.csv",
        "args": ["--mode", "multi", "--board", "global",
                 "--gpu", "1", "--cpu", "16"],
    },
    {
        "name": "B_mixed",
        "input": "mixed.csv",
        "args": ["--mode", "multi", "--board", "rw"],
    },
]

for board in ("global", "rw"):
    for read_ms in (15, 0):
        CONFIGS.append({
            "name": f"C_{board}{read_ms}",
            "input": "mixed.csv",
            "args": [
                "--mode", "multi",
                "--board", board,
                "--readers", "6",
                "--read-ms", str(read_ms),
            ],
        })

METRICS = [
    "input", "rejected", "completed", "accepted",
    "bad_reads", "reads", "elapsed_ms", "full_elapsed_ms",
    "throughput", "mean_queue_ms", "mean_resource_ms",
    "mean_commit_wait_ms",
]

def run_command(command, log_path):
    try:
        result = subprocess.run(
            command,
            cwd=ROOT,
            capture_output=True,
            text=True,
            timeout=TIMEOUT,
        )
        log_path.write_text(
            result.stdout + result.stderr,
            encoding="utf-8"
        )
        return result.returncode
    except subprocess.TimeoutExpired as error:
        log_path.write_text(
            f"TIMEOUT after {TIMEOUT} seconds\n"
            f"{error.stdout or ''}\n{error.stderr or ''}",
            encoding="utf-8"
        )
        return 124

def main():
    if not PROGRAM.exists():
        print("ERROR: minijudge does not exist. Run make first.")
        return 1

    raw_results = []

    print(f"Official configurations: {len(CONFIGS)}")
    print(f"Repetitions per configuration: {REPETITIONS}")
    print(f"Total runs: {len(CONFIGS) * REPETITIONS}")

    for config in CONFIGS:
        input_path = ROOT / "workloads" / config["input"]

        if not input_path.exists():
            print(f"ERROR: Missing input: {input_path}")
            return 1

        for repetition in range(1, REPETITIONS + 1):
            run_name = f"run_{repetition}"
            output = (
                ROOT / "runs" / "official_benchmarks"
                / config["name"] / run_name
            )
            output.mkdir(parents=True, exist_ok=True)

            print(
                f"\n[{len(raw_results) + 1}/36] "
                f"{config['name']} | {run_name}"
            )

            command = [
                str(PROGRAM),
                "--input", str(input_path.relative_to(ROOT)),
                *config["args"],
                "--out", str(output.relative_to(ROOT)),
            ]

            status = run_command(
                command, output / "execution.log"
            )

            if status != 0:
                print(f"FAIL: execution returned {status}")
                return 1

            validation = [
                sys.executable,
                str(VALIDATOR),
                "--input", str(input_path.relative_to(ROOT)),
                "--out", str(output.relative_to(ROOT)),
            ]

            status = run_command(
                validation, output / "validation.log"
            )

            if status != 0:
                print(f"FAIL: validation returned {status}")
                print((output / "validation.log").read_text())
                return 1

            with (output / "summary.csv").open(
                newline="", encoding="utf-8"
            ) as file:
                summary = next(csv.DictReader(file))

            record = {
                "group": config["name"][0],
                "configuration": config["name"],
                "run": repetition,
                "input_file": config["input"],
                "output_dir": str(output.relative_to(ROOT)),
            }

            record.update({
                key: summary[key] for key in METRICS
            })

            raw_results.append(record)
            print("PASS: execution and validation")

    raw_path = ROOT / "runs/official_benchmark_results.csv"
    median_path = ROOT / "runs/official_benchmark_medians.csv"

    fields = list(raw_results[0].keys())

    with raw_path.open("w", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=fields)
        writer.writeheader()
        writer.writerows(raw_results)

    median_rows = []

    for config in CONFIGS:
        records = [
            row for row in raw_results
            if row["configuration"] == config["name"]
        ]

        median = {
            "configuration": config["name"],
            "input_file": config["input"],
            "runs": len(records),
        }

        for metric in METRICS:
            median[metric] = statistics.median(
                float(row[metric]) for row in records
            )

        median_rows.append(median)

    with median_path.open(
        "w", newline="", encoding="utf-8"
    ) as file:
        writer = csv.DictWriter(
            file, fieldnames=list(median_rows[0].keys())
        )
        writer.writeheader()
        writer.writerows(median_rows)

    print("\n===================================")
    print("ALL 36 OFFICIAL RUNS PASSED")
    print("Configurations: 12")
    print("Repetitions: 3")
    print(f"Raw results: {raw_path.relative_to(ROOT)}")
    print(f"Median results: {median_path.relative_to(ROOT)}")
    print("===================================")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
