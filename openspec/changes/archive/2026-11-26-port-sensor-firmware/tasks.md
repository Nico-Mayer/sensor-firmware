# Tasks

## 1. Bring over the sketch

- [x] 1.1 Copy `firmware.ino` and `arduino_secrets.h.example` from `C:\Users\nico\projects\personal\climate-mono\firmware\` (commit `6b0751c`) into `firmware/`. Do not copy `firmware/mise.toml` or `firmware/.gitignore`. Verify with `git diff --no-index -w` against the source that both files show no difference.
- [x] 1.2 Add `firmware/build/` and `firmware/arduino_secrets.h` to the root `.gitignore`. Verify: create `firmware/arduino_secrets.h` from the example and an empty `firmware/build/x`, then `git status --short` lists neither and `git check-ignore` matches both.

## 2. Toolchain and tasks in the root `mise.toml`

- [x] 2.1 Add `arduino-cli = "1.5.1"` to `[tools]` and `ESP_FQBN`, `ESP_BOARD_OPTIONS` to `[env]`. Verify `mise install` succeeds with no secrets header present and `mise exec -- arduino-cli version` prints 1.5.1.
- [x] 2.2 Add the `deps` task (ESP32 core 3.3.11, `Adafruit SHT4x Library@1.0.5`, `Adafruit SSD1306@2.5.17`, their dependencies pinned, `shell = "bash -c"`). Verify `mise run deps` exits 0 and `arduino-cli core list` and `arduino-cli lib list` show exactly these versions.
- [x] 2.3 Add the `compile` task with `sources`, `outputs`, relative paths and `shell = "bash -c"`. Verify on Windows: with the secrets header copied from the example, `mise run compile` exits 0 and writes `firmware/build/firmware.ino.bin`.
- [x] 2.4 Verify compile caching: a second `mise run compile` does not start the compiler, and it starts again after touching `firmware/firmware.ino`. Add mise cache settings only if this check fails without them.
- [x] 2.5 Verify `mise run compile` gives the same result when started from inside `firmware/`, and fails with a message naming `arduino_secrets.h` when the header is removed.
- [x] 2.6 Add the port snippet and the `flash` and `monitor` tasks (`interactive = true`, `flash` depends on `compile`). Verify with no device and no `ESP_PORT`: `mise run flash` exits non-zero, names `ESP_PORT`, and does not call `arduino-cli upload`. Verify `mise tasks ls` lists `deps`, `compile`, `flash` and `monitor` with descriptions.

## 3. Checks that need the device

- [ ] 3.1 With the ESP32 connected and `ESP_PORT` unset, check that the port snippet picks the right port from `arduino-cli board list`. Adjust the filter if it does not. Verify `mise run flash` uploads and reports success.
- [ ] 3.2 Verify `mise run monitor` shows live log lines such as `T=... C RH=... %`, and that `ESP_PORT=<port> mise run monitor` uses the given port.
- [ ] 3.3 With real values in `firmware/arduino_secrets.h`, verify the serial log shows `POST succeeded: HTTP 2xx` and the reading appears in the dashboard.

## 4. Wrap up

- [x] 4.1 Run `hk check` and `openspec validate port-sensor-firmware`. Verify both pass.
- [x] 4.2 Commit in atomic conventional commits (sketch, tasks, specs). Name the source repo and commit `6b0751c` in the body of the sketch commit. Verify `git status` is clean and no secrets header is tracked.

## Workflow follow-up

- Run on macOS once: `mise run deps`, `mise run compile` and the device checks in group 3.
- Archive the change after review.
- Remove `firmware/` from `climate-mono` in a separate change there.
