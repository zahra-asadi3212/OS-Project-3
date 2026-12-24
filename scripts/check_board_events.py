import csv
import math
import sys

from collections import Counter


WRITERS = 8
READERS = 6

WRITES_PER_WRITER = 100
READS_PER_READER = 50

EXPECTED_RESULTS = 800

EXPECTED_HEADER = [
    "time_ms", "event", "id",
    "thread", "a", "b", "c"
]


def require(condition, message):

    if not condition:
        raise ValueError(message)


def validate(board):

    path = (
        f"runs/scoreboard_logger_test/"
        f"{board}/events.csv"
    )

    active_readers = set()

    waiting_writers = set()

    active_writer = None

    committed_in_write = False

    commits = Counter()

    read_counts = Counter()

    write_counts = Counter()

    event_counts = Counter()

    accepted_count = 0

    peak_readers = 0

    peak_waiting = 0

    last_time = 0.0

    with open(path, newline="") as file:

        reader = csv.DictReader(file)

        require(
            reader.fieldnames == EXPECTED_HEADER,
            "Invalid CSV header"
        )

        for line, row in enumerate(reader, start=2):

            time = float(row["time_ms"])

            event = row["event"]

            job = int(row["id"])

            thread = int(row["thread"])

            a = int(row["a"])
            b = int(row["b"])
            c = int(row["c"])

            event_counts[event] += 1

            require(
                math.isfinite(time)
                and time >= last_time,
                f"Invalid timestamp at line {line}"
            )

            last_time = time

            if event != "commit":

                require(
                    job == -1,
                    f"Invalid board event ID at line {line}"
                )

            if event in ("read_enter", "read_exit"):

                require(
                    0 <= thread < READERS,
                    f"Invalid reader at line {line}"
                )

            else:

                require(
                    0 <= thread < WRITERS,
                    f"Invalid writer at line {line}"
                )

            if event == "read_enter":

                require(
                    active_writer is None,
                    f"Reader entered during write at line {line}"
                )

                require(
                    thread not in active_readers,
                    f"Duplicate reader entry at line {line}"
                )

                if board == "rw":

                    require(
                        not waiting_writers,
                        f"Writer preference violated at line {line}"
                    )

                if board == "global":

                    require(
                        not active_readers,
                        f"Concurrent global readers at line {line}"
                    )

                active_readers.add(thread)

                read_counts[thread] += 1

            elif event == "read_exit":

                require(
                    thread in active_readers,
                    f"Reader exit without entry at line {line}"
                )

                active_readers.remove(thread)

            elif event == "write_wait":

                require(
                    board == "rw",
                    f"Unexpected global write_wait at line {line}"
                )

                require(
                    thread not in waiting_writers,
                    f"Duplicate writer wait at line {line}"
                )

                require(
                    active_writer != thread,
                    f"Active writer requested again at line {line}"
                )

                waiting_writers.add(thread)

            elif event == "write_enter":

                require(
                    active_writer is None,
                    f"Multiple active writers at line {line}"
                )

                require(
                    not active_readers,
                    f"Writer entered during read at line {line}"
                )

                if board == "rw":

                    require(
                        thread in waiting_writers,
                        f"Writer entered without wait at line {line}"
                    )

                    waiting_writers.remove(thread)

                active_writer = thread

                committed_in_write = False

                write_counts[thread] += 1

            elif event == "commit":

                require(
                    active_writer == thread,
                    f"Commit without write lock at line {line}"
                )

                require(
                    not active_readers,
                    f"Commit during read at line {line}"
                )

                require(
                    not committed_in_write,
                    f"Multiple commits in one write at line {line}"
                )

                require(
                    1 <= job <= EXPECTED_RESULTS,
                    f"Invalid job ID at line {line}"
                )

                require(
                    thread == (job - 1) // WRITES_PER_WRITER,
                    f"Incorrect job owner at line {line}"
                )

                require(
                    commits[job] == 0,
                    f"Duplicate commit at line {line}"
                )

                require(
                    a == int(job % 2 == 0),
                    f"Incorrect accepted value at line {line}"
                )

                require(
                    b == 0 and c == 0,
                    f"Invalid commit fields at line {line}"
                )

                commits[job] += 1

                accepted_count += a

                committed_in_write = True

            elif event == "write_exit":

                require(
                    active_writer == thread,
                    f"Invalid writer exit at line {line}"
                )

                require(
                    committed_in_write,
                    f"Write ended without commit at line {line}"
                )

                active_writer = None

                committed_in_write = False

            else:

                raise ValueError(
                    f"Unknown event at line {line}"
                )

            require(
                active_writer is None
                or not active_readers,
                f"Reader/writer overlap at line {line}"
            )

            if event != "commit":

                expected_state = (
                    len(active_readers),
                    int(active_writer is not None),
                    len(waiting_writers)
                )

                require(
                    (a, b, c) == expected_state,
                    f"Incorrect logged state at line {line}"
                )

            peak_readers = max(
                peak_readers,
                len(active_readers)
            )

            peak_waiting = max(
                peak_waiting,
                len(waiting_writers)
            )

    expected_events = Counter({
        "read_enter": 300,
        "read_exit": 300,
        "write_enter": 800,
        "write_exit": 800,
        "commit": 800
    })

    if board == "rw":

        expected_events["write_wait"] = 800

    require(
        event_counts == expected_events,
        "Incorrect event counts"
    )

    for job in range(1, EXPECTED_RESULTS + 1):

        require(
            commits[job] == 1,
            f"Job {job} commit count is not 1"
        )

    for thread in range(READERS):

        require(
            read_counts[thread] == READS_PER_READER,
            f"Incorrect read count for reader {thread}"
        )

    for thread in range(WRITERS):

        require(
            write_counts[thread] == WRITES_PER_WRITER,
            f"Incorrect write count for writer {thread}"
        )

    require(
        accepted_count == 400,
        "Incorrect total accepted count"
    )

    require(
        not active_readers,
        "Readers still active"
    )

    require(
        active_writer is None,
        "Writer still active"
    )

    require(
        not waiting_writers,
        "Writers still waiting"
    )

    print(f"\n===== Board Validation: {board} =====")

    checks = [
        "CSV header",
        "Chronological event order",
        "Valid event and thread IDs",
        "Reader/writer mutual exclusion",
        "Single active writer",
        "Writer preference (RW only)",
        "Correct logged board state",
        "Valid reader enter/exit pairs",
        "Valid writer enter/exit pairs",
        "Commit inside write lock",
        "Exactly one commit per write",
        "Unique and complete job IDs",
        "Correct job ownership",
        "Correct accepted values",
        "Correct per-thread operation counts",
        "Correct total event counts",
        "No remaining active readers",
        "No remaining active writer",
        "No remaining waiting writers"
    ]

    for check in checks:

        if check == "Writer preference (RW only)" \
                and board == "global":

            print(f"{check}: N/A")

        else:

            print(f"{check}: PASS")

    print(f"\nPeak active readers: {peak_readers}")

    print(f"Peak waiting writers: {peak_waiting}")

    print(f"Total commits: {sum(commits.values())}")

    print(f"Total accepted: {accepted_count}")

    print(f"Total events: {sum(event_counts.values())}")

    print(f"\n{board} validation passed!")


try:

    validate("global")

    validate("rw")

    print("\nAll board event checks passed!")

except (ValueError, OSError, KeyError, TypeError) as error:

    print(f"FAIL: {error}")

    sys.exit(1)
