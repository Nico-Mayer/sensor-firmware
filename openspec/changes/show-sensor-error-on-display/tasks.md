# Tasks

## 1. Firmware

- [x] 1.1 In `firmware/firmware.ino`, track whether the last read failed and make the display rendering show "Sensor error" in that state, also before the first good read. Verify `mise run compile` exits 0.
- [x] 1.2 Flash the device. Verify the serial log shows a normal start with a reading and no fault, and that the accessory is still paired.
- [ ] 1.3 Manual, owner: unplug the sensor for one read. Verify the OLED shows "Sensor error", and shows the reading again after the sensor is back.

## 2. Wrap up

- [x] 2.1 Run `hk check --all` and `openspec validate show-sensor-error-on-display --strict`. Verify both pass.
- [x] 2.2 Commit in conventional commits. Verify `git status` is clean.
