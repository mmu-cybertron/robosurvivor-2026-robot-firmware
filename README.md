# RoboSurvivor 2026 Robot Firmware

STM32 firmware workspace for bringing the RoboSurvivor 2026 planning strategy onto real hardware.

The repo is organized around three ideas:

- `CMake` is the authoritative build entrypoint.
- `STM32CubeMX` configuration is kept in-repo for board bring-up and regen.
- simulator-generated STM32 planning tables are imported as committed build
  inputs under [`generated/plans`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/generated/plans).

Current host-side workflow:

- choose a `layout_id` explicitly
- choose a plan mode: `omni`, `bus`, or `bus_live`
- execute either an imported plan table or the live bus policy against the
  shared route table
- inspect progress using host tests and the host debug runner

## Layout

- [`include`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/include): public app interfaces.
- [`firmware`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/firmware): handwritten firmware logic modules.
- [`generated/cubemx`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/generated/cubemx): board config, startup, and linker assets.
- [`generated/plans`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/generated/plans): imported planning tables from the simulator repo.
- [`tests/host`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/tests/host): native host-side regression tests.
- [`tools`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/tools): import and validation scripts.

## Local commands

New collaborators should start with
[`CONTRIBUTING.md`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/CONTRIBUTING.md)
for setup, workflow, and team rules.

Recommended first-run bootstrap:

```bash
npm ci
python3 tools/validate_stm32_tables.py --tables-dir generated/plans
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Host configure, build, and test:

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Host debug runner:

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/robosurvivor_host_debug_runner
```

The runner prompts for:

- `layout_id`
- mode: `bus`, `bus_live`, or `omni`
- run mode: `step` or `auto`

Runner commands in `step` mode:

- `s`: apply success and advance
- `f`: stop immediately with failure
- `q`: print current state and quit

Runner behavior in `auto` mode:

- automatically applies success for each step
- prints a compact one-line trace
- prints a final summary at the end

Import and validate planning tables:

```bash
python3 tools/import_stm32_tables.py
python3 tools/validate_stm32_tables.py --tables-dir generated/plans
```

Imported plan families:

- `generated_plan_table.*`: omniscient plan family
- `generated_plan_table_bus_route.*`: bus-route plan family
- `generated_plan_table_lifo.*`: alternate LiFo plan family
- `generated_layouts.*` and `generated_routes.*`: shared layout and route tables

Mode meanings:

- `omni`: precomputed omniscient imported plan table
- `bus`: precomputed bus-policy imported plan table
- `bus_live`: observed-only post-pickup bus policy. It uses the firmware-side
  lightweight router for runtime scoring and only reasons from colors revealed
  after a successful pickup.

`bus_live` implementation note:

- the policy itself does not read the true layout colors
- future STM32 sensing should report pickup reveals through
  `app_match_apply_pick_reveal(...)`
- the host debug runner currently injects those reveal events from the chosen
  `layout_id` so hidden-layout logic can be exercised before sensors exist

Cross-compile firmware when `arm-none-eabi-gcc` is available:

```bash
cmake --preset firmware-debug
cmake --build --preset firmware-debug
```

Commit policy and repo automation:

```bash
npm ci
npm run lint:commits
npm run validate:generated
```

## Current target

- board: `NUCLEO-G431RB`
- MCU family: `STM32G4`
- runtime model: bare-metal superloop + interrupt-driven peripherals

## Notes

- The imported simulator tables currently compile through a small compatibility
  shim at the build layer because the generated plan source emits action tokens
  without the `ACT_` prefix used by the generated header.
- `STM32CubeMX` is not needed for the host debug runner or host tests.
- The CubeMX area includes a committed `.ioc` file and minimal board startup
  assets so CI can build an image before full peripheral bring-up is added.
