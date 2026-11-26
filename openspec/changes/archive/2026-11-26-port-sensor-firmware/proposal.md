# Proposal

## Why

The ESP32 sensor firmware lives in the `climate-mono` monorepo next to the web dashboard. It gets its own repository so firmware and dashboard can change and release separately. This repo is still empty apart from tooling, so the firmware, its developer tasks and its specs must be brought over.

## What Changes

- Add the Arduino sketch from `climate-mono/firmware/` (source commit `6b0751c`) under `firmware/`, with no behavior change: `firmware.ino` and `arduino_secrets.h.example`.
- Add the firmware developer tasks to the root `mise.toml`: install toolchain, compile, flash, monitor. Pin `arduino-cli`, the ESP32 core and the Adafruit libraries to the same versions as the source, plus their dependencies.
- Make the tasks work on Windows (Git Bash) as well as macOS. The source tasks only detect macOS serial ports (`/dev/cu.*`).
- Ignore the build output and the secrets header in the root `.gitignore`.
- Bring over the two specs that describe the firmware: `sensor-reading-upload` unchanged, and `dev-environment` reduced to its firmware parts.
- Add minimal project context to `openspec/config.yaml` (already done as part of this proposal).

Out of scope:

- Removing the firmware from `climate-mono`.
- Carrying over git history. The port is a plain copy that names the source commit.
- Any change to firmware behavior, the payload or the ingest endpoint.
- CI builds and release automation.

## Capabilities

### New Capabilities

- `sensor-reading-upload`: how the firmware buffers readings, records capture time and posts batches to the ingest endpoint. Copied from `climate-mono` with the same wording.
- `dev-environment`: the developer interface of this repo: firmware tasks, pinned toolchain, secrets handling, compile caching and serial port resolution.

### Modified Capabilities

None. This repo has no specs yet.

## Impact

- New files: `firmware/firmware.ino`, `firmware/arduino_secrets.h.example`.
- Changed files: `mise.toml` (tools, env, tasks), `.gitignore`.
- New dependency for developers: `arduino-cli` 1.5.1 through mise, plus the ESP32 core 3.3.11 (large download) installed by an explicit task.
- The sensor keeps posting to the same endpoint with the same payload, so the dashboard in `climate-mono` is not affected.
