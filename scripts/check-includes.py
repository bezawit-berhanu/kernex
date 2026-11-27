#!/usr/bin/env python3
"""Enforce KX-04 / NFR-PORT-002: portable core and monitor headers must not include OS headers."""

import sys
from pathlib import Path

FORBIDDEN_INCLUDES = (
    "<windows.h>",
    "<unistd.h>",
    "<sys/utsname.h>",
    "<sys/stat.h>",
    "<linux/",
)


def main() -> int:
    violations = []
    for folder in (Path("include/kernex/core"), Path("include/kernex/monitor")):
        if not folder.exists():
            continue
        for header in sorted(folder.rglob("*.hpp")):
            text = header.read_text(encoding="utf-8")
            for idx, line in enumerate(text.splitlines(), start=1):
                stripped = line.strip()
                if stripped.startswith("#include"):
                    for bad in FORBIDDEN_INCLUDES:
                        if bad in stripped:
                            violations.append(f"{header}:{idx}: forbidden OS include {bad}")

    if violations:
        for v in violations:
            print(v, file=sys.stderr)
        return 1

    print("Include boundary check passed: portable headers contain zero OS-specific includes.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
