# Design

## Context

Source: `climate-mono/firmware/` at commit `6b0751c`. It holds four files: `firmware.ino` (451 lines, one sketch), `arduino_secrets.h.example`, `mise.toml` and `.gitignore`. There is no populated `arduino_secrets.h` in the source checkout and there are no firmware tests.

Target: this repo has a root `mise.toml` that already defines a `setup` task (agent skills and git hooks, run by the `postinstall` hook), an `hk.pkl` with whitespace and line ending fixers on pre-commit, and a general `.gitignore`. It has no code and no specs.

Constraints found while reading:

- arduino-cli requires the main `.ino` file to have the same name as its folder.
- The source tasks are POSIX shell and detect the port with `ls /dev/cu.*`, which only works on macOS. The current development machine is Windows with Git Bash. mise on Windows does not run task bodies in a POSIX shell by default.
- The source `mise.toml` names its toolchain install task `setup`, which collides with the existing root `setup` task.

## Goals / Non-Goals

**Goals:**

- The sketch compiles in this repo with the same toolchain versions as the source.
- One `mise.toml` for the whole repo.
- Tasks run on Windows (Git Bash) and macOS.

**Non-Goals:**

- Refactoring the sketch or splitting it into several files.
- Linux serial port detection beyond what falls out of the chosen approach.
- A README. The task descriptions and the secrets example are the documentation for now.

## Decisions

### Keep the sketch in `firmware/`

`firmware/firmware.ino` is copied byte for byte. Putting the sketch in the repo root would force the file to be named after the clone directory (`sensor-firmware.ino`) and break for anyone who clones under another name. A subfolder keeps the name stable and keeps build output out of the root.

### Move the tasks into the root `mise.toml`

`firmware/mise.toml` is not copied. Its tools, env and tasks are merged into the root `mise.toml`, so tasks are found from anywhere in the repo and there is one place for pins. A nested config would only load when the shell is inside `firmware/`, which makes no sense in a repo that holds nothing but firmware.

Tasks use paths relative to the repo root (`firmware`, `firmware/build`). mise runs a task in the directory of its config file by default, so no `cd` and no absolute path template is needed. This also avoids passing Windows backslash paths through bash.

Alternative considered: copy `firmware/mise.toml` unchanged. Rejected for the reason above and because it would keep the macOS only port detection.

### Task names

| Task | Does |
| --- | --- |
| `deps` | Install the ESP32 core and the Adafruit libraries with their dependencies |
| `compile` | Compile the sketch into `firmware/build` |
| `flash` | Compile, then upload to the device |
| `monitor` | Open the serial monitor at 115200 baud |

The source `setup` task becomes `deps` because root `setup` already exists. `deps` is not added to the `postinstall` hook: the ESP32 core is a large download and should not run on every `mise install`.

### Pins

Same versions as the source: `arduino-cli` 1.5.1 in `[tools]`, ESP32 core `esp32:esp32@3.3.11` and `Adafruit SHT4x Library@1.0.5`, `Adafruit SSD1306@2.5.17` in the `deps` task. Their dependencies are pinned too (`Adafruit GFX Library@2.0.0`, `Adafruit BusIO@1.17.4`, `Adafruit Unified Sensor@1.1.15`) and installed with `--no-deps`, so no library version floats. The source left these three unpinned. Board settings stay in `[env]`: `ESP_FQBN=esp32:esp32:esp32s3`, `ESP_BOARD_OPTIONS=CDCOnBoot=cdc`.

### Run task bodies in bash

Each firmware task sets `shell = "bash -c"`, the same way the existing root `setup` task does. This keeps one task body for both operating systems. Alternative: separate `run_windows` bodies. Rejected, it doubles every task.

### Resolve the port inside the task

The source computes `ESP_PORT` in `[env]` with a template that shells out to `ls /dev/cu.*`. That is replaced by a small bash snippet used by `flash` and `monitor`:

1. Use `$ESP_PORT` when it is set.
2. Otherwise take the first port that `arduino-cli board list` reports as a USB serial port.
3. If the result is empty, print a message that names `ESP_PORT` and exit 1.

`arduino-cli board list` reports `COM` ports on Windows and `/dev/cu.*` on macOS, so one snippet covers both. The two-line snippet is repeated in both tasks. mise expands `$name` references inside `[vars]`, so a shared variable would need extra escaping for little gain. The hidden `_require-port` task from the source is dropped, because a separate task cannot hand a resolved value to the task that depends on it.

### Ignore rules go in the root `.gitignore`

`firmware/.gitignore` is not copied. Two lines are added to the root file: `firmware/build/` and `firmware/arduino_secrets.h`. `.DS_Store` is already there.

### Specs are copied, not rewritten

`sensor-reading-upload` is copied from `climate-mono` with its wording unchanged, because the firmware behavior does not change. One requirement ("Pending readings are delivered in batches") is split in two, because its text was over the 500 character limit of `openspec validate --strict`. `dev-environment` is written new for this repo with only the firmware parts. The frontend rules and the "root defines no tasks" rule of the source spec do not apply here.

## Risks / Trade-offs

- [Port detection is not verified on hardware] The exact `arduino-cli board list` output for an ESP32-S3 in USB CDC mode was not checked on Windows or macOS. → A task verifies it with the device connected. `ESP_PORT` always works as a fallback.
- [`[task_config.cache]` from the source may not be a valid mise setting] It was not checked against mise 2026.11. → Do not copy it blindly. The compile task declares `sources` and `outputs`. The "run twice" check decides if anything more is needed.
- [hk fixers may touch the copied sketch] The pre-commit hook fixes trailing whitespace, final newlines and mixed line endings, so the committed file can differ from the source by whitespace. → Accept it. Compare with `git diff --no-index -w` against the source.
- [No history] `git blame` in this repo starts at the port commit. → The commit body names the source repo and commit.
- [Two copies of the firmware] Until it is removed from `climate-mono`, both repos hold the sketch. → Out of scope here, listed in the proposal.

## Migration Plan

1. Copy the sketch and the secrets example.
2. Extend `mise.toml` and `.gitignore`.
3. Run `mise install`, `mise run deps`, `mise run compile`.
4. With the device connected, run `mise run flash` and `mise run monitor`.

Rollback: revert the commits. Nothing outside this repo changes.
