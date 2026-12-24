import argparse
from pathlib import Path

from validate_run import validate_run
from validate_events import validate_events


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

        print("===== Results and Summary =====")

        validate_run(
            args.input,
            args.out
        )

        print()
        print("===== Events =====")

        validate_events(
            args.input,
            args.out
        )

    except (
        AssertionError,
        OSError,
        ValueError,
        KeyError,
        TypeError
    ) as error:

        print(f"FAIL: {error}")

        return 1

    print()
    print("ALL MINIJUDGE CHECKS PASSED!")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
