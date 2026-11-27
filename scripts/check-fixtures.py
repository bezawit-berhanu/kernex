#!/usr/bin/env python3
"""Validate that all procfs test fixtures are readable UTF-8 and non-empty."""

import sys
from pathlib import Path


def main() -> int:
    fixtures_dir = Path("tests/fixtures")
    if not fixtures_dir.exists():
        print("tests/fixtures directory missing", file=sys.stderr)
        return 1

    count = 0
    for f in sorted(fixtures_dir.rglob("*")):
        if f.is_file():
            data = f.read_text(encoding="utf-8")
            if not data.strip():
                print(f"Empty fixture file: {f}", file=sys.stderr)
                return 1
            count += 1

    print(f"Validated {count} procfs fixture files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
