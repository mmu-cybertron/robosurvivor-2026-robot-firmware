# Firmware Architecture

The firmware currently supports a host-first execution path for stepping through
imported RoboSurvivor plans before STM32 peripheral integration.

Current execution flow:

1. choose a `layout_id`
2. choose a plan mode: `omniscient` or `bus_route`
3. decode the next high-level action from the imported plan table
4. resolve the target node and route through the generated route table
5. update logical match state after success
6. continue until failure or plan completion

## Runtime modules

- `app_match`: top-level coordinator plus host-runner execution loop.
- `app_match_state`: logical match state for carried locks/resources, picked
  slots, current node, and plan step progression.
- `app_layout_inference`: older layout-inference scaffold, currently not part of
  the selected host runner flow.
- `app_plan_executor`: dual-mode plan selection and decoding for imported
  `omniscient` and `bus_route` tables.
- `app_route`: target resolution and route-table access against generated node
  pairs.
- `app_nav_fsm`: navigation finite-state-machine skeleton.
- `app_manipulator`: manipulator action skeleton.
- `app_fallback`: fallback escalation state machine.
- `app_debug_cli`: host-only parsing helpers for layout, mode, and run-mode
  input.
- `app_debug_format`: host-only formatting helpers for actions, state, and
  compact trace output.

## Build layers

- `generated/cubemx`: board startup, linker script, and `.ioc` configuration.
- `generated/plans`: committed simulator-generated STM32 tables, including
  `omniscient`, `bus_route`, `lifo`, layout, and route artifacts.
- `firmware` and `include`: handwritten embedded application logic.
- `tests/host`: host-native regression coverage for logic that does not require
  MCU peripherals.
- `tools/host`: host-only debug executables such as the interactive/auto trace
  runner.
