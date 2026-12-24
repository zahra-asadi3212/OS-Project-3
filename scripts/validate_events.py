import argparse
from collections import deque
from pathlib import Path

from validate_run import (
    load_csv,
    require,
    nonnegative_number,
    INPUT_HEADER,
    RESULT_HEADER,
    SUMMARY_HEADER
)

EVENT_HEADER = (
    "time_ms,event,id,thread,a,b,c"
).split(",")


def validate_events(input_path, output_dir):

    submissions = load_csv(input_path, INPUT_HEADER)

    results = load_csv(
        output_dir / "results.csv",
        RESULT_HEADER
    )

    summaries = load_csv(
        output_dir / "summary.csv",
        SUMMARY_HEADER
    )

    require(len(summaries) == 1, "Invalid summary")

    summary = summaries[0]

    events = load_csv(
        output_dir / "events.csv",
        EVENT_HEADER
    )

    jobs = {
        int(row["id"]): row
        for row in submissions
    }

    result_map = {
        int(row["id"]): row
        for row in results
    }

    capacity = tuple(
        int(summary[r])
        for r in ("cpu", "mem", "gpu")
    )

    needs = {
        job_id: tuple(
            int(row[r])
            for r in ("cpu", "mem", "gpu")
        )
        for job_id, row in jobs.items()
    }

    feasible = {
        job_id
        for job_id in jobs
        if all(
            n <= c
            for n, c in zip(
                needs[job_id], capacity
            )
        )
    }

    impossible = set(jobs) - feasible

    workers = int(summary["workers"])
    queue_capacity = int(summary["queue"])
    slot_capacity = int(summary["slots"])
    mode = summary["mode"]
    board = summary["board"]

    queue = deque()

    state = {
        job_id: "new"
        for job_id in jobs
    }

    owners = {}
    busy_workers = {}

    stopped_workers = set()

    used = [0, 0, 0]

    active_resources = set()
    active_slots = set()

    active_readers = set()
    waiting_writers = set()

    active_writer = None
    committed_in_write = False

    poison_enqueued = 0
    poison_dequeued = 0

    read_count = 0
    last_time = 0.0

    peak_queue = 0
    peak_slots = 0
    peak_readers = 0
    peak_resources = [0, 0, 0]

    for index, row in enumerate(events, start=2):

        event = row["event"]
        job_id = int(row["id"])
        thread = int(row["thread"])

        a, b, c = (
            int(row[k])
            for k in ("a", "b", "c")
        )

        time = nonnegative_number(
            row["time_ms"], "time_ms"
        )

        def check(condition, message):
            require(
                condition,
                f"Line {index} ({event}, "
                f"id={job_id}): {message}"
            )

        check(
            time >= last_time,
            "Nonchronological timestamp"
        )

        last_time = time

        def transition(before, after):
            check(
                job_id in feasible,
                "Invalid feasible job"
            )

            check(
                state[job_id] == before,
                f"Expected state {before}"
            )

            state[job_id] = after

        def check_owner():
            check(
                owners.get(job_id) == thread,
                "Incorrect worker owner"
            )

        # Producer events

        if event == "reject":

            check(
                job_id in impossible,
                "Incorrect rejection"
            )

            check(
                state[job_id] == "new",
                "Duplicate rejection"
            )

            check(thread >= 0, "Invalid producer")

            check((a, b, c) == (0, 0, 0),
                  "Invalid reject payload")

            check(poison_enqueued == 0,
                  "Reject after poison")

            state[job_id] = "rejected"

        elif event == "submit":

            check(thread >= 0, "Invalid producer")

            check(poison_enqueued == 0,
                  "Submit after poison")

            check((a, b, c) == (0, 0, 0),
                  "Invalid submit payload")

            transition("new", "submitted")

        # Queue events

        elif event == "enqueue":

            if job_id == -1:

                check(thread == -1,
                      "Invalid poison producer")

                check(
                    all(
                        s not in ("new", "submitted")
                        for s in state.values()
                    ),
                    "Poison before producers finished"
                )

                poison_enqueued += 1

                check(
                    poison_enqueued <= workers,
                    "Too many poison pills"
                )

            else:

                check(thread >= 0,
                      "Invalid producer")

                check(poison_enqueued == 0,
                      "Normal enqueue after poison")

                transition("submitted", "queued")

            queue.append(job_id)

            check(
                len(queue) <= queue_capacity,
                "Queue capacity exceeded"
            )

            check(
                (a, b, c) == (len(queue), 0, 0),
                "Incorrect enqueue size"
            )

            peak_queue = max(
                peak_queue, len(queue)
            )

        elif event == "dequeue":

            check(
                0 <= thread < workers,
                "Invalid worker"
            )

            check(
                thread not in stopped_workers,
                "Stopped worker dequeued again"
            )

            check(
                thread not in busy_workers,
                "Worker already has a job"
            )

            check(bool(queue), "Empty dequeue")

            check(
                queue.popleft() == job_id,
                "FIFO violation"
            )

            check(
                (a, b, c) == (len(queue), 0, 0),
                "Incorrect dequeue size"
            )

            if job_id == -1:

                poison_dequeued += 1
                stopped_workers.add(thread)

            else:

                transition("queued", "dequeued")

                owners[job_id] = thread
                busy_workers[thread] = job_id

        # Resource request

        elif event == "request":

            transition("dequeued", "requested")
            check_owner()

            check(
                (a, b, c) == needs[job_id],
                "Incorrect resource request"
            )

        # Multi-resource mode

        elif event == "resource_acquire":

            check(mode == "multi",
                  "Resource event in slots mode")

            transition("requested", "acquired")
            check_owner()

            active_resources.add(job_id)

            for i in range(3):

                used[i] += needs[job_id][i]

                check(
                    0 <= used[i] <= capacity[i],
                    "Resource capacity exceeded"
                )

                peak_resources[i] = max(
                    peak_resources[i], used[i]
                )

            check(
                tuple(used) == (a, b, c),
                "Incorrect resource usage"
            )

        elif event == "resource_release":

            check(mode == "multi",
                  "Resource event in slots mode")

            transition("finished", "released")
            check_owner()

            check(
                job_id in active_resources,
                "Release without acquire"
            )

            active_resources.remove(job_id)

            for i in range(3):

                used[i] -= needs[job_id][i]

                check(
                    0 <= used[i] <= capacity[i],
                    "Invalid resource usage"
                )

            check(
                tuple(used) == (a, b, c),
                "Incorrect release payload"
            )

        # Slots mode

        elif event == "slot_acquire":

            check(mode == "slots",
                  "Slot event in multi mode")

            transition("requested", "acquired")
            check_owner()

            active_slots.add(job_id)

            check(
                len(active_slots) <= slot_capacity,
                "Slot capacity exceeded"
            )

            check(
                (a, b, c) ==
                (len(active_slots), 0, 0),
                "Incorrect active slot count"
            )

            peak_slots = max(
                peak_slots, len(active_slots)
            )

        elif event == "slot_release":

            check(mode == "slots",
                  "Slot event in multi mode")

            transition("finished", "released")
            check_owner()

            check(
                job_id in active_slots,
                "Release without slot acquire"
            )

            active_slots.remove(job_id)

            check(
                (a, b, c) ==
                (len(active_slots), 0, 0),
                "Incorrect active slot count"
            )

        # Judging lifecycle

        elif event == "run_start":

            transition("acquired", "running")
            check_owner()

            check(
                (a, b, c) == (0, 0, 0),
                "Invalid run_start payload"
            )

        elif event == "run_end":

            transition("running", "finished")
            check_owner()

            check(
                (a, b, c) == (0, 0, 0),
                "Invalid run_end payload"
            )

        # Scoreboard reader-writer events

        elif event in (
            "read_enter",
            "read_exit",
            "write_wait",
            "write_enter",
            "write_exit"
        ):

            check(job_id == -1,
                  "Invalid board event ID")

            check(thread >= 0,
                  "Invalid board thread ID")

            if event == "read_enter":

                check(active_writer is None,
                      "Reader overlaps writer")

                check(
                    thread not in active_readers,
                    "Duplicate reader entry"
                )

                if board == "global":

                    check(not active_readers,
                          "Concurrent global readers")

                else:

                    check(not waiting_writers,
                          "Writer preference violated")

                active_readers.add(thread)

                peak_readers = max(
                    peak_readers,
                    len(active_readers)
                )

            elif event == "read_exit":

                check(
                    thread in active_readers,
                    "Reader exited without entry"
                )

                active_readers.remove(thread)
                read_count += 1

            elif event == "write_wait":

                check(board == "rw",
                      "write_wait in global mode")

                check(
                    thread in busy_workers,
                    "Writer has no active job"
                )

                check(
                    state[busy_workers[thread]]
                    == "released",
                    "Writer requested before release"
                )

                check(
                    thread not in waiting_writers
                    and active_writer != thread,
                    "Duplicate waiting writer"
                )

                waiting_writers.add(thread)

            elif event == "write_enter":

                check(active_writer is None,
                      "Multiple active writers")

                check(not active_readers,
                      "Writer overlaps readers")

                check(
                    thread in busy_workers,
                    "Writer has no active job"
                )

                check(
                    state[busy_workers[thread]]
                    == "released",
                    "Write before resource release"
                )

                if board == "rw":

                    check(
                        thread in waiting_writers,
                        "Writer entered without wait"
                    )

                    waiting_writers.remove(thread)

                active_writer = thread
                committed_in_write = False

            elif event == "write_exit":

                check(active_writer == thread,
                      "Incorrect writer exit")

                check(committed_in_write,
                      "Writer exited without commit")

                active_writer = None
                committed_in_write = False

                del busy_workers[thread]

            check(
                (a, b, c) == (
                    len(active_readers),
                    int(active_writer is not None),
                    len(waiting_writers)
                ),
                "Incorrect board state"
            )

        # Commit

        elif event == "commit":

            transition("released", "committed")
            check_owner()

            check(active_writer == thread,
                  "Commit without write lock")

            check(not active_readers,
                  "Commit overlaps readers")

            check(not committed_in_write,
                  "Multiple commits in one write")

            check(
                (a, b, c) == (
                    int(jobs[job_id]["accepted"]),
                    0, 0
                ),
                "Incorrect commit payload"
            )

            check(
                job_id in result_map,
                "Commit missing from results"
            )

            check(
                int(result_map[job_id]["worker"])
                == thread,
                "Result worker mismatch"
            )

            committed_in_write = True

        else:

            check(False, "Unknown event")

    # Final invariants

    require(not queue, "Final queue not empty")

    require(
        poison_enqueued == poison_dequeued == workers,
        "Incorrect poison pill count"
    )

    require(
        stopped_workers == set(range(workers)),
        "Not all workers stopped"
    )

    require(not busy_workers,
            "Workers still own jobs")

    require(
        used == [0, 0, 0],
        "Resources not fully released"
    )

    require(not active_resources,
            "Active resource allocations remain")

    require(not active_slots,
            "Active slots remain")

    require(not active_readers,
            "Active readers remain")

    require(not waiting_writers,
            "Waiting writers remain")

    require(active_writer is None,
            "Active writer remains")

    require(
        all(state[j] == "committed" for j in feasible),
        "Incomplete feasible jobs"
    )

    require(
        all(state[j] == "rejected" for j in impossible),
        "Missing rejected jobs"
    )

    require(
        read_count == int(summary["reads"]),
        "Read count mismatch"
    )

    require(
        set(result_map) == feasible,
        "Results and events mismatch"
    )

    require(
        last_time <=
        float(summary["full_elapsed_ms"]) + 0.001,
        "Event outside execution interval"
    )

    print("Chronological timestamps: PASS")
    print("Submission lifecycle: PASS")
    print("FIFO and queue capacity: PASS")
    print("Poison pills and worker termination: PASS")
    print("Resource and slot invariants: PASS")
    print("Reader-writer mutual exclusion: PASS")
    print("Writer preference: PASS")
    print("Release before commit: PASS")
    print("Events and results consistency: PASS")
    print("Final state invariants: PASS")

    print()
    print(f"Total events: {len(events)}")
    print(f"Peak queue size: {peak_queue}")
    print(f"Peak active slots: {peak_slots}")
    print(f"Peak resources: {peak_resources}")
    print(f"Peak concurrent readers: {peak_readers}")
    print(f"Completed reads: {read_count}")

    print()
    print("All event checks passed!")


def main():

    parser = argparse.ArgumentParser()

    parser.add_argument(
        "--input", type=Path, required=True
    )

    parser.add_argument(
        "--out", type=Path, required=True
    )

    args = parser.parse_args()

    try:

        validate_events(args.input, args.out)

    except (
        AssertionError, OSError, ValueError,
        KeyError, TypeError
    ) as error:

        print(f"FAIL: {error}")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
