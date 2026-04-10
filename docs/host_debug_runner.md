# Host Debug Runner

The host debug runner is a host-only tool for inspecting imported RoboSurvivor
plans and the live hidden-layout `bus_live` policy without STM32 hardware.

It is for logic debugging, not production control.

## Prerequisites

- imported STM32 tables under
  [`generated/plans`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/generated/plans)
- debug host build completed

Build and run:

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/robosurvivor_host_debug_runner
```

## Inputs

The runner prompts for:

- `layout_id`
- mode: `bus`, `bus_live`, or `omni`
- run mode: `step` or `auto`

## Step Mode

`step` mode prints the current action, target node, route, and logical match
state, then waits for a command.

Commands:

- `s`: apply success and advance
- `f`: stop immediately and exit non-zero
- `q`: print the current state and quit

For `bus_live`, a successful `PICK_RESOURCE` also prints a reveal line and
updates observed slot knowledge through the same match API that future sensor
code should call.

Recent pickup-output note:

- known-layout modes may print a separate `Pick Colour: ...` line for
  `PICK_RESOURCE` steps
- `bus_live` intentionally does not print that line before reveal
- summary and rationale:
  [`docs/pick-colour-output-change.md`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/docs/pick-colour-output-change.md)

Example:

```text
Layout ID: 0
Mode (bus|bus_live|omni): omni
Run mode (step|auto) [step]: step
Command [s=success, f=fail, q=quit]:
```

## Auto Mode

`auto` mode simulates success for every step until the plan finishes.

It prints a compact one-line trace per step and ends with a final summary.

Example:

```text
Layout ID: 0
Mode (bus|bus_live|omni): omni
Run mode (step|auto) [step]: auto
[step 00] PICK_LOCK RED -> LOCK_RED | node=START step=0 ...
Final: node=START step=25 ... completed=yes
```

## Notes

- `omni` uses the omniscient imported plan family.
- `bus` uses the bus-route imported plan family.
- `bus_live` uses the live heuristic bus policy plus the firmware-side
  lightweight router and observed post-pickup slot knowledge.
- `auto` does not simulate hardware; it only applies logical success.
- in `bus_live`, `auto` injects reveal events from the chosen host-side
  `layout_id` immediately after each successful pickup
- route details remain verbose in `step` mode and compact in `auto` mode.

## Current Limitations

- no retry loop
- no fallback simulation
- no manipulator/nav hardware integration
- no auto-run export file output
