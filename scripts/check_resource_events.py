import csv
import math
import sys

from collections import Counter


PATH = "runs/resource_logger_test/events.csv"

TOTAL = (8, 16, 2)

JOBS = {
    1: (3, 4, 0),
    2: (2, 6, 1),
    3: (2, 6, 1),
    4: (1, 2, 1)
}

EXPECTED_HEADER = [
    "time_ms", "event", "id",
    "thread", "a", "b", "c"
]


def require(condition, message):

    if not condition:
        raise ValueError(message)


def validate():

    used = [0, 0, 0]

    peak = [0, 0, 0]

    active = {}

    acquired = Counter()
    released = Counter()

    last_time = 0.0

    event_count = 0

    with open(PATH, newline="") as file:

        reader = csv.DictReader(file)

        require(
            reader.fieldnames == EXPECTED_HEADER,
            "Invalid CSV header"
        )

        for line, row in enumerate(reader, start=2):

            event_count += 1

            time = float(row["time_ms"])
            event = row["event"]
            job = int(row["id"])
            worker = int(row["thread"])

            logged = (
                int(row["a"]),
                int(row["b"]),
                int(row["c"])
            )

            require(
                math.isfinite(time)
                and time >= last_time,
                f"Invalid timestamp at line {line}"
            )

            last_time = time

            require(
                job in JOBS,
                f"Invalid job ID at line {line}"
            )

            require(
                worker == job - 1,
                f"Invalid worker at line {line}"
            )

            need = JOBS[job]

            if event == "resource_acquire":

                require(
                    job not in active
                    and acquired[job] == 0,
                    f"Duplicate acquire at line {line}"
                )

                require(
                    all(
                        used[i] + need[i] <= TOTAL[i]
                        for i in range(3)
                    ),
                    f"Impossible allocation at line {line}"
                )

                for i in range(3):

                    used[i] += need[i]

                active[job] = worker

                acquired[job] += 1

            elif event == "resource_release":

                require(
                    job in active,
                    f"Release before acquire at line {line}"
                )

                require(
                    active[job] == worker,
                    f"Wrong release worker at line {line}"
                )

                for i in range(3):

                    used[i] -= need[i]

                del active[job]

                released[job] += 1

            else:

                raise ValueError(
                    f"Unknown event at line {line}"
                )

            require(
                all(
                    0 <= used[i] <= TOTAL[i]
                    for i in range(3)
                ),
                f"Resource capacity violation at line {line}"
            )

            require(
                tuple(used) == logged,
                f"Incorrect logged usage at line {line}"
            )

            for i in range(3):

                peak[i] = max(peak[i], used[i])

    require(
        event_count == 2 * len(JOBS),
        "Incorrect event count"
    )

    for job in JOBS:

        require(
            acquired[job] == 1,
            f"Job {job} acquire count is not 1"
        )

        require(
            released[job] == 1,
            f"Job {job} release count is not 1"
        )

    require(
        not active,
        "Some jobs still hold resources"
    )

    require(
        used == [0, 0, 0],
        "Resources were not fully restored"
    )

    print("===== Resource Event Validation =====")

    checks = [
        "CSV header",
        "Chronological event order",
        "Valid job and worker IDs",
        "All-or-nothing allocation",
        "Resource capacity invariant",
        "Accurate logged resource usage",
        "Exactly-once acquire",
        "Exactly-once release",
        "No release before acquire",
        "Matching acquire/release workers",
        "No remaining active jobs",
        "All resources restored",
        "Correct total event count"
    ]

    for check in checks:

        print(f"{check}: PASS")

    print(f"\nPeak CPU: {peak[0]}/{TOTAL[0]}")
    print(f"Peak MEM: {peak[1]}/{TOTAL[1]}")
    print(f"Peak GPU: {peak[2]}/{TOTAL[2]}")

    print(f"Total events: {event_count}")

    print("\nAll resource event checks passed!")


try:

    validate()

except (ValueError, OSError, KeyError, TypeError) as error:

    print(f"FAIL: {error}")

    sys.exit(1)
