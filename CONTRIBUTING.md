# Contributing

This repo is shared by multiple collaborators. The main goal is to keep
handwritten firmware logic, imported planning artifacts, and CubeMX-generated
board files clearly separated so changes stay reviewable and reproducible.

## First-Time Setup

Install these tools locally:

- `git`
- `cmake`
- `python3`
- `node` and `npm`
- `arm-none-eabi-gcc` for firmware builds
- optional but recommended: `clang-format`, `cppcheck`

Then run:

```bash
npm ci
python3 tools/validate_stm32_tables.py --tables-dir generated/plans
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

If you are working on embedded build or bring-up tasks, also run:

```bash
cmake --preset firmware-debug
cmake --build --preset firmware-debug
```

## Branch and Commit Workflow

- Do not work directly on `main`.
- Create one branch per task or bug fix.
- Use Conventional Commits.
- Open a pull request for every change.
- Wait for CI before merging.

Example:

```bash
git checkout -b codex/<short-task-name>
git add .
git commit -m "feat(app): add route executor bootstrap"
git push -u origin codex/<short-task-name>
```

## Ownership Rules

### Handwritten firmware

Edit these normally:

- [`include`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/include)
- [`firmware`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/firmware)
- [`tests/host`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/tests/host)
- [`tools`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/tools)

### Imported planning tables

Do not hand-edit files in
[`generated/plans`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/generated/plans).

Update them only with:

```bash
python3 tools/import_stm32_tables.py
python3 tools/validate_stm32_tables.py --tables-dir generated/plans
```

### CubeMX-generated board files

Treat
[`generated/cubemx`](/Users/yoyojun/Documents/GitHub/robosurvivor-2026-robot-firmware/generated/cubemx)
as generated board-support code.

- Commit `.ioc` changes together with regenerated outputs.
- Do not put application logic into CubeMX-generated files.
- Keep handwritten behavior in the repo’s app/platform modules.

## Before Opening a PR

Run the checks that match your change:

```bash
npm run validate:generated
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

If your change affects firmware cross-builds:

```bash
cmake --preset firmware-debug
cmake --build --preset firmware-debug
```

If your change updates planning tables:

```bash
python3 tools/import_stm32_tables.py
python3 tools/validate_stm32_tables.py --tables-dir generated/plans
```

## Review Expectations

- Keep PRs focused.
- Explain whether a change touches handwritten code, generated plans, or CubeMX output.
- Mention any required hardware assumptions in the PR description.
- If CI fails, fix the branch before asking for review.

## Recommended Team Habits

- Reserve one teammate as the reviewer for CubeMX regeneration changes.
- Prefer app/module changes over quick edits in generated code.
- Update docs when onboarding steps or tool expectations change.
- Keep the README short and repo-oriented; put collaborator process here.
