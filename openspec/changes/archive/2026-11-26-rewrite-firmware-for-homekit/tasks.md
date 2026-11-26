# Tasks

## 1. Toolchain

- [x] 1.1 Add `HomeSpan@2.1.8` to the `deps` task in `mise.toml`. Check with `arduino-cli lib deps` if it needs further libraries and pin those too. Verify `mise run deps` exits 0 and `arduino-cli lib list` shows HomeSpan 2.1.8.
- [x] 1.2 Set `ESP_BOARD_OPTIONS` to `CDCOnBoot=cdc,PartitionScheme=min_spiffs`. Verify `mise run compile` still exits 0 for the current sketch and reports a maximum program size of about 1.9 MB.

## 2. Secrets

- [x] 2.1 In `firmware/arduino_secrets.h.example`, remove `SENSOR_API_URL` and add `SENSOR_HOMEKIT_SETUP_CODE` with a placeholder and a note that it must be eight digits. Verify the example lists exactly the three values the sketch uses.
- [x] 2.2 Manual, owner: put the real WiFi credentials and a setup code into the local `firmware/arduino_secrets.h`. Verify `git status` does not list the file.

## 3. Rewrite the sketch

- [x] 3.1 Read the HomeSpan 2.1.8 reference and its temperature sensor example in the installed library. Confirm the calls for WiFi credentials, setup code, temperature range and fault status. Update `design.md` if a decision does not hold.
- [x] 3.2 Replace `firmware/firmware.ino` with the HomeSpan accessory: information service, temperature and humidity services, sensor read every 60 s with a 10 s retry, fault status on a failed or non-finite read. Remove all upload code. Verify `mise run compile` exits 0 and the sketch fits the partition.
- [x] 3.3 Carry over the display rendering and the debounced button toggle. Verify by compile, and by reading the code that no path can block the loop for longer than a quarter of a second apart from HomeSpan itself.
- [x] 3.4 Verify the removal: `rg -n "HTTPClient|backlog|capturedAt|configTime|SENSOR_API_URL" firmware` finds nothing.

## 4. Checks on the device

- [x] 4.1 `mise run flash` uploads to the board with `ESP_PORT` unset. Verify the serial log shows the sensor reading, the WiFi connection and HomeSpan waiting for pairing.
- [x] 4.2 Manual, owner: add the accessory in the Home app with the setup code. Verify it shows temperature and humidity that match the OLED, and that a wrong code is refused.
- [x] 4.3 Press the button. Verify the OLED turns off and on, also right after a reset while WiFi is still connecting.
- [x] 4.4 Manual, owner: power cycle the device. Verify the Home app shows it as reachable again without a new pairing.
- [x] 4.5 Manual, owner: switch the WiFi off for two minutes and on again. Verify the OLED keeps updating meanwhile and the accessory comes back in the Home app.
- [x] 4.6 Unplug the sensor, or hold its SDA line, for one read. Verify the serial log names the failure and the Home app keeps the last value. The fault status itself is only visible in apps that show it, such as Eve, not in the Home app. Verify the log and value recover after the sensor is back.

## 5. Wrap up

- [x] 5.1 Run `hk check --all` and `openspec validate rewrite-firmware-for-homekit --strict`. Verify both pass.
- [x] 5.2 Commit in atomic conventional commits (toolchain, secrets example, sketch, specs). Mark the sketch commit as breaking. Verify `git status` is clean and no secrets header is tracked.

## Workflow follow-up

- Archive the change after review. This deletes the `sensor-reading-upload` main spec.
- Remove the sensor ingest path from `climate-mono` in a separate change there, if it is no longer wanted.
