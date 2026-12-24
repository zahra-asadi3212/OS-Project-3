import csv
import math
import sys

from collections import Counter


PATH = "runs/slots_logger_test/events.csv"

CAPACITY = 3
WORKERS = 8

EXPECTED_HEADER = [
    "time_ms", "event", "id",
    "thread", "a", "b", "c"
]


def require(condition, message):

    if not condition:
        raise ValueError(message)


def validate():

    active = {}

    acquired = Counter()
    released = Counter()

    peak = 0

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

            a = int(row["a"])
            b = int(row["b"])
            c = int(row["c"])

            require(
                math.isfinite(time)
                and time >= last_time,
                f"Invalid timestamp at line {line}"
            )

            last_time = time

            require(
                1 <= job <= WORKERS,
                f"Invalid job ID at line {line}"
            )

            require(
                worker == job - 1,
                f"Invalid worker at line {line}"
            )

            require(
                b == 0 and c == 0,
                f"Invalid b/c at line {line}"
            )

            if event == "slot_acquire":

                require(
                    job not in active
                    and acquired[job] == 0,
                    f"Duplicate acquire at line {line}"
                )

                require(
                    len(active) < CAPACITY,
                    f"No free slot at line {line}"
                )

                active[job] = worker

                acquired[job] += 1

            elif event == "slot_release":

                require(
                    job in active,
                    f"Release before acquire at line {line}"
                )

                require(
                    active[job] == worker,
                    f"Wrong release worker at line {line}"
                )

                del active[job]

                released[job] += 1

            else:

                raise ValueError(
                    f"Unknown event at line {line}"
                )

            require(
                0 <= len(active) <= CAPACITY,
                f"Slot capacity violation at line {line}"
            )

            require(
                a == len(active),
                f"Incorrect active count at line {line}"
            )

            peak = max(peak, len(active))

    require(
        event_count == 2 * WORKERS,
        "Incorrect event count"
    )

    for job in range(1, WORKERS + 1):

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
        "Some slots are still occupied"
    )

    print("===== Slot Event Validation =====")

    checks = [
        "CSV header",
        "Chronological event order",
        "Valid job and worker IDs",
        "Slot capacity invariant",
        "Accurate active slot count",
        "Exactly-once acquire",
        "Exactly-once release",
        "No release before acquire",
        "Matching acquire/release workers",
        "All slots released",
        "Correct total event count"
    ]

    for check in checks:

        print(f"{check}: PASS")

    print(f"\nPeak active slots: {peak}/{CAPACITY}")

    print(f"Final active slots: {len(active)}")

    print(f"Total events: {event_count}")

    print("\nAll slot event checks passed!")


try:

    validate()

except (ValueError, OSError, KeyError, TypeError) as error:

    print(f"FAIL: {error}")

    sys.exit(1)
