import csv
import math
import sys

from collections import deque, Counter


PATH = "runs/queue_logger_test/events.csv"

CAPACITY = 1
PRODUCERS = 4
WORKERS = 8
JOBS_PER_PRODUCER = 25
JOBS = PRODUCERS * JOBS_PER_PRODUCER

EXPECTED_HEADER = [
    "time_ms", "event", "id",
    "thread", "a", "b", "c"
]


def require(condition, message):

    if not condition:
        raise ValueError(message)


def validate():

    queue = deque()

    enqueued = Counter()
    dequeued = Counter()

    stopped_workers = set()

    last_time = 0.0
    event_count = 0
    poison_started = False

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
            thread = int(row["thread"])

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
                b == 0 and c == 0,
                f"Invalid b/c at line {line}"
            )

            require(
                job == -1 or 1 <= job <= JOBS,
                f"Invalid job ID at line {line}"
            )

            if event == "enqueue":

                if job == -1:

                    poison_started = True

                    require(
                        thread == -1,
                        f"Invalid poison producer at {line}"
                    )

                else:

                    require(
                        not poison_started,
                        f"Job after poison pill at {line}"
                    )

                    expected_producer = (
                        (job - 1) // JOBS_PER_PRODUCER
                    )

                    require(
                        thread == expected_producer,
                        f"Invalid producer at line {line}"
                    )

                queue.append(job)

                enqueued[job] += 1

            elif event == "dequeue":

                require(
                    0 <= thread < WORKERS,
                    f"Invalid worker at line {line}"
                )

                require(
                    thread not in stopped_workers,
                    f"Stopped worker used at line {line}"
                )

                require(
                    len(queue) > 0,
                    f"Dequeue from empty queue at {line}"
                )

                expected_job = queue.popleft()

                require(
                    job == expected_job,
                    f"FIFO violation at line {line}"
                )

                dequeued[job] += 1

                if job == -1:

                    stopped_workers.add(thread)

            else:

                raise ValueError(
                    f"Unknown event at line {line}"
                )

            require(
                0 <= len(queue) <= CAPACITY,
                f"Capacity violation at line {line}"
            )

            require(
                a == len(queue),
                f"Incorrect queue size at line {line}"
            )

    require(
        event_count == 2 * (JOBS + WORKERS),
        "Incorrect event count"
    )

    for job in range(1, JOBS + 1):

        require(
            enqueued[job] == 1,
            f"Job {job} enqueue count is not 1"
        )

        require(
            dequeued[job] == 1,
            f"Job {job} dequeue count is not 1"
        )

    require(
        enqueued[-1] == WORKERS,
        "Incorrect poison enqueue count"
    )

    require(
        dequeued[-1] == WORKERS,
        "Incorrect poison dequeue count"
    )

    require(
        len(stopped_workers) == WORKERS,
        "Not all workers stopped"
    )

    require(
        len(queue) == 0,
        "Final queue is not empty"
    )

    print("===== Queue Event Validation =====")

    checks = [
        "CSV header",
        "Chronological event order",
        "Valid producer and worker IDs",
        "FIFO ordering",
        "No dequeue from empty queue",
        "Queue capacity invariant",
        "Accurate queue size in events",
        "Exactly-once enqueue",
        "Exactly-once dequeue",
        "Correct poison pill count",
        "All workers stopped",
        "Final queue empty",
        "Correct total event count"
    ]

    for check in checks:

        print(f"{check}: PASS")

    print(f"Total events: {event_count}")

    print("\nAll queue event checks passed!")


try:

    validate()

except (ValueError, OSError, KeyError, TypeError) as error:

    print(f"FAIL: {error}")

    sys.exit(1)
