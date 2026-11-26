# Design

## Context

`firmware/firmware.ino` is one 451 line sketch. About two thirds of it is the upload path (backlog, timestamps, HTTP, network task), which goes away. The rest stays in spirit: SHT45 on I2C (SDA 8, SCL 9), SSD1306 OLED at 0x3C, a button on GPIO 4 with a 50 ms debounce, a read every 60 s with a 10 s retry.

Facts checked on the connected board and toolchain:

- The board is an ESP32-S3 with 16 MB flash, on COM3.
- The current build uses 1,056,265 bytes, 80% of the default 1.3 MB app partition.
- HomeSpan 2.1.8 is in the Arduino library index. Its README asks for core 3.3.0 or newer, a 1.9 MB app partition, and names 3.3.8 as the newest core it was tested with. This repo pins core 3.3.11.
- The board offers `PartitionScheme=min_spiffs` (1.9 MB app with OTA), the scheme HomeSpan recommends.
- The local `firmware/arduino_secrets.h` holds example values only. The real WiFi credentials are in the firmware that runs on the device now, not on this machine.

## Goals / Non-Goals

**Goals:**

- A small sketch that is mostly HomeSpan setup plus the existing sensor, display and button code.
- No own WiFi or network code. HomeSpan owns the connection.

**Non-Goals:**

- Splitting the sketch into several files.
- HomeSpan extras: status LED, control button, OTA, web log, WiFi setup access point.
- Keeping any part of the upload code for later.

## Decisions

### HomeSpan 2.1.8 on the current core

Pin `HomeSpan@2.1.8` in the `deps` task and keep core 3.3.11. If the sketch does not compile or does not pair on 3.3.11, pin the core to 3.3.8, the newest version HomeSpan names as tested. Matter was the alternative; it was ruled out in the discussion because only Apple Home matters and HomeSpan is simpler.

### Partition scheme `min_spiffs`

`ESP_BOARD_OPTIONS` becomes `CDCOnBoot=cdc,PartitionScheme=min_spiffs`. It gives the 1.9 MB that HomeSpan needs and works with the default 4 MB flash setting, so `FlashSize` does not have to change even though the board has 16 MB. A 16 MB scheme would give more room that nothing here needs.

### One accessory, two services

One accessory with the required information service, a temperature sensor service and a humidity sensor service. Each sensor service also carries a fault status, which is how a failed read is shown in HomeKit. The temperature range is widened to the SHT45 range of -40 to 125 degrees Celsius, because HomeKit's default lower limit is 0.

### WiFi and setup code come from the secrets header

`arduino_secrets.h` keeps `SENSOR_WIFI_SSID` and `SENSOR_WIFI_PASSWORD`, loses `SENSOR_API_URL` and gains `SENSOR_HOMEKIT_SETUP_CODE` (eight digits). Both are handed to HomeSpan at startup, after `homeSpan.begin()`. HomeSpan halts with a serial message when the setup code is not eight digits or is a trivial code, such as the placeholder in the example. HomeSpan then connects and reconnects by itself, so `ensureWifi()` is deleted. Alternative: HomeSpan's own WiFi setup over serial or a temporary access point. Rejected, the header already exists and needs no extra steps.

### Everything runs in `loop()`

`loop()` calls HomeSpan's poll function, the button check and the timed sensor read. No FreeRTOS task, no mutex: the only shared state was the backlog, which is gone. If the HomeSpan poll turns out to block long enough to break the quarter second button requirement during WiFi connect, switch to HomeSpan's background polling and keep button and sensor in `loop()`.

### What is kept from the old sketch

Pin numbers, the display rendering, the button debounce, the sensor start with retry, the check for non-finite values, and the wrap-safe `due()` timer helper. They are copied over, not redesigned.

### The button stays ours

HomeSpan's optional control button and status LED are not configured. GPIO 4 only toggles the display. Unpairing or a factory reset of HomeKit data is done through HomeSpan's serial commands.

## Risks / Trade-offs

- [HomeSpan API details are written from memory] Names of calls and characteristics were not checked against the 2.1.8 sources. → The first coding task reads the library's reference and example for a temperature sensor before writing code.
- [Core 3.3.11 is newer than HomeSpan's tested 3.3.8] → Compile and pair first; fall back to 3.3.8 if either fails.
- [The device loses its working firmware] Flashing replaces the upload firmware and its WiFi credentials. → The real credentials must be in the local secrets header before the first flash. This is a manual step for the owner.
- [The dashboard goes quiet] `climate-mono` gets no readings after the flash. → Accepted, stated in the proposal.
- [Serial output is shared with HomeSpan] HomeSpan prints its own log and reads commands on the same port. → Keep our log lines short; no input handling of our own.
- [Pairing can only be checked by a person] The Home app steps cannot be automated. → They are separate tasks marked as manual.

## Migration Plan

1. Put the real WiFi credentials and a setup code into `firmware/arduino_secrets.h`.
2. `mise run deps`, then `mise run flash`.
3. Add the accessory in the Home app with the setup code.

Rollback: check out the commit before this change, set `SENSOR_API_URL` again and flash. The partition scheme goes back with it.
