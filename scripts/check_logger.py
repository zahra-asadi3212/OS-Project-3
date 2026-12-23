import csv
import math
from collections import Counter

path = "runs/logger_test/events.csv"

with open(path, newline="") as file:

    reader = csv.DictReader(file)

    header = reader.fieldnames

    rows = list(reader)

times = [float(row["time_ms"]) for row in rows]

ids = [int(row["id"]) for row in rows]

threads = Counter(
    int(row["thread"]) for row in rows
)

checks = {

    "Correct header":
        header == [
            "time_ms", "event", "id",
            "thread", "a", "b", "c"
        ],

    "Correct event count":
        len(rows) == 8000,

    "Unique event IDs":
        len(set(ids)) == 8000,

    "All IDs present":
        set(ids) == set(range(1, 8001)),

    "Correct events per thread":
        threads == {
            i: 1000 for i in range(8)
        },

    "Valid timestamps":
        all(
            math.isfinite(t) and t >= 0
            for t in times
        ),

    "Non-decreasing timestamps":
        all(
            times[i] <= times[i + 1]
            for i in range(len(times) - 1)
        ),

    "Correct event names":
        all(
            row["event"] == "test_event"
            for row in rows
        ),

    "Correct event values":
        all(
            int(row["id"]) ==
            int(row["thread"]) * 1000
            + int(row["a"]) + 1
            and 0 <= int(row["a"]) < 1000
            and int(row["b"]) == 0
            and int(row["c"]) == 0
            for row in rows
        )
}

print("===== Logger Validation =====")

for name, passed in checks.items():

    print(
        f"{name}: "
        f"{'PASS' if passed else 'FAIL'}"
    )

passed = all(checks.values())

print(
    "\nFinal result:",
    "PASS" if passed else "FAIL"
)

raise SystemExit(0 if passed else 1)
