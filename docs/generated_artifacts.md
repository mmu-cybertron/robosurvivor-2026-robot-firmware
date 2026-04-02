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

## Validation

Run:

```bash
python3 tools/validate_stm32_tables.py --tables-dir generated/plans
```

The validator checks:

- all expected generated files exist
- key public symbols are present
- layout count and route/plan table declarations match expected dimensions

CI also runs this validation and uploads a checksum manifest for the imported
tables.
