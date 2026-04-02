#!/usr/bin/env python3

from __future__ import annotations

import argparse
import shutil
from pathlib import Path

from validate_stm32_tables import REQUIRED_FILES, validate_tables


DEFAULT_SOURCE = Path("/Users/yoyojun/Documents/GitHub/path-planning-simulator/generated/stm32")
DEFAULT_DESTINATION = Path("generated/plans")


def copy_tables(source_dir: Path, destination_dir: Path) -> None:
    destination_dir.mkdir(parents=True, exist_ok=True)
    for filename in REQUIRED_FILES:
        shutil.copy2(source_dir / filename, destination_dir / filename)


def main() -> int:
    parser = argparse.ArgumentParser(description="Import generated STM32 tables from the simulator repo.")
    parser.add_argument("--source-dir", type=Path, default=DEFAULT_SOURCE, help="Simulator generated/stm32 directory.")
    parser.add_argument("--destination-dir", type=Path, default=DEFAULT_DESTINATION, help="Destination for imported tables.")
    args = parser.parse_args()

    source_dir = args.source_dir.resolve()
    destination_dir = args.destination_dir.resolve()

    source_errors = validate_tables(source_dir)
    if source_errors:
        print(f"source directory is not valid: {source_dir}")
        for error in source_errors:
            print(f"- {error}")
        return 1

    copy_tables(source_dir, destination_dir)

    destination_errors = validate_tables(destination_dir)
    if destination_errors:
        print(f"destination validation failed: {destination_dir}")
        for error in destination_errors:
            print(f"- {error}")
        return 1

    print(f"copied {len(REQUIRED_FILES)} files to {destination_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
