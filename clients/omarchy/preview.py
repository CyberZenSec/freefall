"""Print an instant command for a simulated Linux screen. Never dispatch it."""
import sys

from freefall import instant


def main():
    try:
        intent = instant.match(sys.stdin.read(2001), platform="linux")
        if intent is None:
            return 2
        for line in instant.plan(intent, 1280, 720, pointer=(640, 360)):
            print(line)
    except instant.InstantError:
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
