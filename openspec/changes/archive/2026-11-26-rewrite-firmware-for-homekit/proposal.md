# Proposal

## Why

The sensor should show up in Apple Home. Today it only posts readings to the dashboard in `climate-mono`, and none of that upload path is needed any more.

## What Changes

- **BREAKING** Rewrite `firmware/firmware.ino` as a HomeKit accessory built on the HomeSpan library. The sensor pairs with Apple Home over WiFi and reports temperature and relative humidity.
- **BREAKING** Remove the HTTP upload: the backlog, capture timestamps, NTP sync, batching and the network task. The dashboard in `climate-mono` gets no more data from this sensor.
- Keep the OLED and the button that turns the display on and off.
- Replace `SENSOR_API_URL` in the secrets header with a HomeKit setup code. WiFi credentials stay in the header.
- Add HomeSpan 2.1.8 to the pinned libraries and switch the build to a larger app partition, because HomeSpan needs at least 1.9 MB.

Out of scope:

- Matter, or any ecosystem other than Apple Home.
- History of readings. Apple Home shows the current value only.
- Over-the-air updates.
- Changes to `climate-mono`.

## Capabilities

### New Capabilities

- `homekit-climate-accessory`: how the sensor appears in Apple Home, how it pairs, and how it reports temperature, humidity and sensor faults.
- `local-display`: what the OLED shows and how the button turns it on and off. This behavior exists today but has no spec.

### Modified Capabilities

- `sensor-reading-upload`: all requirements removed. The capability is retired.
- `dev-environment`: the secrets requirement changes from "WiFi credentials and ingest URL" to "WiFi credentials and HomeKit setup code".

## Impact

- `firmware/firmware.ino`: rewritten.
- `firmware/arduino_secrets.h.example`: `SENSOR_API_URL` removed, `SENSOR_HOMEKIT_SETUP_CODE` added. The local `arduino_secrets.h` must be updated by hand.
- `mise.toml`: HomeSpan pin in `deps`, partition scheme in `ESP_BOARD_OPTIONS`.
- The device must be flashed and then paired once in the Home app.
- The `climate-mono` dashboard stops receiving readings from this sensor.
