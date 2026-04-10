# Pick Colour Output Change

This note summarizes the recent debug-runner output change for resource pickup
steps so teammates can quickly understand what changed and why.

## What Changed

For `PICK_RESOURCE` steps, the host debug runner now separates the slot action
from the resource color:

```text
Action: PICK_RESOURCE slot2
Pick Colour: GREEN
```

This replaces the older combined output that could be misleading because the
branch color is not always the same as the actual resource color in that slot.

Example:

- `omni`, layout `1`, step `13`
- target: `R_BLUE_2`
- actual resource color: `GREEN`

The runner now prints:

```text
Step 13
Mode: omni  Layout: 1
Action: PICK_RESOURCE slot2
Pick Colour: GREEN
Target: R_BLUE_2
```

## Mode Behavior

- `omni` and `bus`:
  `Pick Colour` shows the real slot color from the imported layout data.
- `bus_live`:
  `Pick Colour` is intentionally hidden before reveal. The pickup action still
  shows `slotN`, but no color line is printed until the reveal happens.

This keeps hidden-layout behavior correct in `bus_live` while still giving
clearer debug output in known-layout modes.

## Why This Changed

The original output reused the branch color for `PICK_RESOURCE`, which caused
confusing cases such as:

```text
Action: PICK_RESOURCE BLUE slot2
```

That wording suggested the slot held a blue resource, even when the actual
resource in that slot was a different color.

The updated behavior fixes that by:

- keeping `Action` focused on the operation and slot index
- showing the real resource color separately when that information is allowed
  to be known

## Files Touched

- [`firmware/app_debug_format.c`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/firmware/app_debug_format.c)
- [`firmware/app_bus_live_policy.c`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/firmware/app_bus_live_policy.c)
- [`firmware/app_plan_executor.c`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/firmware/app_plan_executor.c)
- [`include/app_debug_format.h`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/include/app_debug_format.h)
- [`tools/host/debug_runner.c`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/tools/host/debug_runner.c)
- [`tests/host/test_debug_cli.c`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/tests/host/test_debug_cli.c)
- [`tests/host/test_bus_live.c`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/tests/host/test_bus_live.c)

## Implementation Summary

- `app_debug_format_action(...)` now formats pickup actions as
  `PICK_RESOURCE slotN`.
- `app_debug_format_pick_color(...)` prints the actual resource color from
  `action.color_id` when it is known.
- known-layout plan decoding now fills pickup `color_id` from
  `g_layouts[layout_id].slots[branch][slot]`.
- `bus_live` pickup actions keep `color_id` unknown before reveal, so hidden
  information is not displayed early.
- the host debug runner prints `Pick Colour: ...` only when the pickup color is
  actually known.

## Verification

The change was checked with:

```bash
./build/debug/robosurvivor_host_tests
ctest --preset debug --output-on-failure
```

Manual spot checks also confirmed:

- `omni`, layout `1`, step `13` shows `Pick Colour: GREEN`
- `bus_live` pickup steps do not show `Pick Colour` before reveal
