# Firmware Architecture

The firmware currently supports a host-first execution path for stepping through
imported RoboSurvivor plans before STM32 peripheral integration.

Current execution flow:

1. choose a `layout_id`
2. choose a plan mode: `omniscient`, `bus_route`, or `bus_live`
3. decode the next high-level action from either an imported plan table or the
   live bus policy
4. resolve the target node and route through the generated route table
5. update logical match state after success
6. for `bus_live` resource pickups, wait for a reveal event before planning the
   next step
6. continue until failure or plan completion

## Runtime modules

- `app_match`: top-level coordinator plus host-runner execution loop.
- `app_match_state`: logical match state for carried locks/resources, picked
  slots, current node, inventory order, elapsed time, and plan step
  progression.
- `app_plan_executor`: mode selection and action decoding for imported
  `omniscient`/`bus_route` tables plus live `bus_live` action generation.
- `app_router`: lightweight on-device routing cost model used by the live bus
  policy and black-zone selection.
- `app_bus_live_policy`: runtime C port of the simulator's
  `BusRevealedAfterPickupPolicy` observed flavor. It uses revealed slot
  knowledge only and does not consume the true layout colors.
- `app_route`: target resolution and route-table access against generated node
  pairs.
- `app_nav_fsm`: navigation finite-state-machine skeleton.
- `app_manipulator`: manipulator action skeleton.
- `app_fallback`: fallback escalation state machine.
- `app_debug_cli`: host-only parsing helpers for layout, mode, and run-mode
  input.
- `app_debug_format`: host-only formatting helpers for actions, state, and
  compact trace output.

## `bus_live` Reveal Boundary

`bus_live` is the only hidden-layout mode in firmware.

- `omni` and precomputed `bus_route` remain known-layout modes.
- `bus_live` keeps a separate knowledge state of observed slot colors.
- after a successful `PICK_RESOURCE`, the match enters a pending-reveal state
  and will not plan the next action until `app_match_apply_pick_reveal(...)`
  supplies the sensed color.
- the host runner currently simulates that reveal from the selected layout so
  the policy can be tested before real sensor integration.

## Execution Environments

The intended architecture is one shared application core with different outer
adapters for host debugging and future STM32 runtime execution.

Shared core:

- `app_match`
- `app_match_state`
- `app_plan_executor`
- `app_route`
- `app_router`
- policy logic such as `app_bus_live_policy`

Host-specific adapter:

- `tools/host/debug_runner.c`
- `app_debug_cli`
- `app_debug_format`
- simulated success/failure and simulated pickup reveal injection

Future STM32-specific adapter:

- board main loop / runtime coordinator
- nav execution over motors and line sensors
- manipulator execution
- color sensor read + classification
- conversion of classified pickup color into `app_match_apply_pick_reveal(...)`

```mermaid
flowchart TD
    Core["Shared Logic Core<br/>app_match<br/>app_match_state<br/>app_plan_executor<br/>app_route<br/>app_router"] --> Host["Host Debug Runner<br/>stdin/stdout<br/>simulated success/failure<br/>simulated reveal"]
    Core --> STM32["Future STM32 Runtime<br/>event loop<br/>nav driver<br/>manipulator driver<br/>sensor/classifier"]
```

Practical rule:

- do not fork the core firmware logic for host and STM32
- keep environment-specific behavior in the host runner or future STM32
  integration layer
- treat `app_match_apply_pick_reveal(...)` as the application-layer seam where
  classified sensor output enters the shared logic

## Build layers

- `generated/cubemx`: board startup, linker script, and `.ioc` configuration.
- `generated/plans`: committed simulator-generated STM32 tables, including
  `omniscient`, `bus_route`, `lifo`, layout, and route artifacts.
- `firmware` and `include`: handwritten embedded application logic.
- `tests/host`: host-native regression coverage for logic that does not require
  MCU peripherals.
- `tools/host`: host-only debug executables such as the interactive/auto trace
  runner.
