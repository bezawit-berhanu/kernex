#!/usr/bin/env python3
"""Initialize and verify the KERNEX local SQLite metadata database."""

import argparse
import os
import sqlite3
from datetime import datetime, timezone
from pathlib import Path


def init_database(db_path: Path, schema_sql_path: Path) -> None:
    db_path.parent.mkdir(parents=True, exist_ok=True)
    sql = schema_sql_path.read_text(encoding="utf-8")

    conn = sqlite3.connect(str(db_path))
    try:
        conn.executescript(sql)
        cur = conn.execute("SELECT COALESCE(MAX(version), 0) FROM schema_migrations;")
        version = cur.fetchone()[0]
        if version < 1:
            now = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
            conn.execute(
                "INSERT INTO schema_migrations (version, name, applied_at) VALUES (?, ?, ?);",
                (1, "0001_initial_schema", now),
            )
            conn.commit()
    finally:
        conn.close()

    if os.name == "posix":
        os.chmod(db_path, 0o600)


def main() -> int:
    parser = argparse.ArgumentParser(description="Initialize KERNEX SQLite metadata DB")
    parser.add_argument("--db", default="kernex.db", help="Path to SQLite database file")
    parser.add_argument(
        "--schema",
        default="db/migrations/0001_initial_schema.sql",
        help="Path to initial SQL migration",
    )
    args = parser.parse_args()
    init_database(Path(args.db), Path(args.schema))
    print(f"Initialized KERNEX metadata database at {args.db}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
