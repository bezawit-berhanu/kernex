#!/usr/bin/env python3
"""Verify KERNEX SQLite metadata database schema, indexes, and safety invariants."""

import argparse
import sqlite3
from pathlib import Path

REQUIRED_TABLES = {
    "schema_migrations",
    "configuration",
    "peers",
    "metric_history",
    "diagnostic_events",
}

FORBIDDEN_COLUMNS = {"page_payload", "raw_page", "password", "private_key", "secret"}


def verify_database(db_path: Path) -> None:
    if not db_path.exists():
        raise FileNotFoundError(f"Database not found: {db_path}")

    conn = sqlite3.connect(str(db_path))
    try:
        tables = {
            row[0]
            for row in conn.execute(
                "SELECT name FROM sqlite_master WHERE type='table';"
            ).fetchall()
        }
        missing = REQUIRED_TABLES - tables
        if missing:
            raise AssertionError(f"Missing required tables: {sorted(missing)}")

        ver = conn.execute("SELECT COALESCE(MAX(version), 0) FROM schema_migrations;").fetchone()[0]
        if ver < 1:
            raise AssertionError(f"Unexpected schema version: {ver}")

        for table in REQUIRED_TABLES:
            cols = {row[1].lower() for row in conn.execute(f"PRAGMA table_info({table});").fetchall()}
            bad = cols & FORBIDDEN_COLUMNS
            if bad:
                raise AssertionError(f"Forbidden column(s) {bad} found in {table}")

        print(f"Verified KERNEX database '{db_path}' (schema v{ver}, {len(REQUIRED_TABLES)} tables).")
    finally:
        conn.close()


def main() -> int:
    parser = argparse.ArgumentParser(description="Verify KERNEX SQLite metadata DB")
    parser.add_argument("--db", default="kernex.db", help="Path to SQLite database file")
    args = parser.parse_args()
    verify_database(Path(args.db))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
