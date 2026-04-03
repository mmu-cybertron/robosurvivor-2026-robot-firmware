# Host Debug Runner

The host debug runner is a host-only tool for inspecting imported RoboSurvivor
plans without STM32 hardware.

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
- mode: `bus` or `omni`
- run mode: `step` or `auto`

## Step Mode

`step` mode prints the current action, target node, route, and logical match
state, then waits for a command.

Commands:

- `s`: apply success and advance
- `f`: stop immediately and exit non-zero
- `q`: print the current state and quit

Example:

```text
Layout ID: 0
Mode (bus|omni): omni
Run mode (step|auto) [step]: step
Command [s=success, f=fail, q=quit]:
```

## Auto Mode

`auto` mode simulates success for every step until the plan finishes.

It prints a compact one-line trace per step and ends with a final summary.

Example:

```text
Layout ID: 0
Mode (bus|omni): omni
Run mode (step|auto) [step]: auto
[step 00] PICK_LOCK RED -> LOCK_RED | node=START step=0 ...
Final: node=START step=25 ... completed=yes
```

## Notes

- `omni` uses the omniscient imported plan family.
- `bus` uses the bus-route imported plan family.
- `auto` does not simulate hardware; it only applies logical success.
- route details remain verbose in `step` mode and compact in `auto` mode.

## Current Limitations

- no retry loop
- no fallback simulation
- no manipulator/nav hardware integration
- no auto-run export file output
