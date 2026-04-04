# Generated STM32 Table Workflow

The planning tables consumed by firmware come from:

- simulator repo: `/Users/yoyojun/Documents/GitHub/path-planning-simulator`
- source directory there: `generated/stm32/`

## Import

Run:

```bash
python3 tools/import_stm32_tables.py
```

This copies the expected STM32 files into
[`generated/plans`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/generated/plans)
and validates the destination after the copy.

Current imported file set:

- `generated_layouts.h`
- `generated_layouts.c`
- `generated_plan_table.h`
- `generated_plan_table.c`
- `generated_plan_table_bus_route.h`
- `generated_plan_table_bus_route.c`
- `generated_plan_table_lifo.h`
- `generated_plan_table_lifo.c`
- `generated_routes.h`
- `generated_routes.c`

Runtime note:

- `bus_live` does not add a new generated plan table. It reuses the shared
  imported routes and computes live policy actions at runtime in firmware.
- the imported layouts are still useful on host today because the debug runner
  uses them to simulate post-pickup reveal events until real sensing exists.

## Validation

Run:

```bash
python3 tools/validate_stm32_tables.py --tables-dir generated/plans
```

The validator checks:

- all expected generated files exist
- key public symbols are present
- layout count and route/plan table declarations match expected dimensions
- the bus-route plan table symbols are present alongside the omniscient and
  LiFo tables

CI also runs this validation and uploads a checksum manifest for the imported
tables.
