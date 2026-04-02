# Firmware Architecture

The initial firmware baseline mirrors the separation described in the simulator
documentation.

## Runtime modules

- `app_match`: top-level match coordinator state.
- `app_match_state`: logical match lifecycle and transitions.
- `app_layout_inference`: candidate filtering for field-layout inference.
- `app_plan_executor`: compact plan decoding and execution targeting.
- `app_route`: route wrapper validation and route-table access points.
- `app_nav_fsm`: navigation finite-state-machine skeleton.
- `app_manipulator`: manipulator action skeleton.
- `app_fallback`: fallback escalation state machine.

## Build layers

- `generated/cubemx`: board startup, linker script, and `.ioc` configuration.
- `generated/plans`: committed simulator-generated STM32 tables.
- `firmware` and `include`: handwritten embedded application logic.
- `tests/host`: host-native regression coverage for logic that does not require
  MCU peripherals.
