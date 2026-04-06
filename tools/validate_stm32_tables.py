#!/usr/bin/env python3

from __future__ import annotations

import argparse
from pathlib import Path


REQUIRED_FILES = (
    "generated_layouts.h",
    "generated_layouts.c",
    "generated_plan_table.h",
    "generated_plan_table.c",
    "generated_plan_table_bus_route.h",
    "generated_plan_table_bus_route.c",
    "generated_plan_table_lifo.h",
    "generated_plan_table_lifo.c",
    "generated_routes.h",
    "generated_routes.c",
)

REQUIRED_SNIPPETS = {
    "generated_layouts.h": (
        "extern const uint16_t g_layout_count;",
        "extern const layout_desc_t g_layouts[576];",
    ),
    "generated_layouts.c": (
        "const uint16_t g_layout_count = 576;",
        "const layout_desc_t g_layouts[576] = {",
    ),
    "generated_plan_table.h": (
        "#define MAX_PLAN_ACTIONS 32",
        "#define PICK_LOCK ACT_PICK_LOCK",
        "#define DROP_LOCK ACT_DROP_LOCK",
        "#define PICK_RESOURCE ACT_PICK_RESOURCE",
        "#define DROP_RESOURCE ACT_DROP_RESOURCE",
        "#define RETURN_START ACT_RETURN_START",
        "extern const plan_desc_t g_plan_table[576];",
    ),
    "generated_plan_table.c": ("const plan_desc_t g_plan_table[576] = {",),
    "generated_plan_table_bus_route.h": ("extern const plan_desc_t g_plan_table_bus_route[576];",),
    "generated_plan_table_bus_route.c": ("const plan_desc_t g_plan_table_bus_route[576] = {",),
    "generated_plan_table_lifo.h": ("extern const plan_desc_t g_plan_table_lifo[576];",),
    "generated_plan_table_lifo.c": ("const plan_desc_t g_plan_table_lifo[576] = {",),
    "generated_routes.h": (
        "#define MAX_ROUTE_STEPS 12",
        "extern const route_entry_t g_route_table[NODE_ID_T_COUNT][NODE_ID_T_COUNT];",
    ),
    "generated_routes.c": ("const route_entry_t g_route_table[NODE_ID_T_COUNT][NODE_ID_T_COUNT] = {",),
}


def validate_tables(tables_dir: Path) -> list[str]:
    errors: list[str] = []

    if not tables_dir.exists():
        return [f"missing tables directory: {tables_dir}"]

    for filename in REQUIRED_FILES:
        path = tables_dir / filename
        if not path.exists():
            errors.append(f"missing required file: {filename}")
            continue

        content = path.read_text()
        for snippet in REQUIRED_SNIPPETS[filename]:
            if snippet not in content:
                errors.append(f"{filename}: missing required snippet `{snippet}`")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate generated STM32 planning tables.")
    parser.add_argument(
        "--tables-dir",
        type=Path,
        default=Path("generated/plans"),
        help="Directory containing imported generated STM32 C files.",
    )
    args = parser.parse_args()

    errors = validate_tables(args.tables_dir.resolve())
    if errors:
        print("validation failed")
        for error in errors:
            print(f"- {error}")
        return 1

    print(f"validation ok: {args.tables_dir.resolve()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
