# Proposal

## Why

When the sensor cannot be read, the OLED keeps showing the last good value and the Home app does not show the fault status. A loose sensor wire can go unnoticed for days. If the sensor is already dead at boot, the OLED stays blank.

## What Changes

- The OLED shows "Sensor error" while the last sensor read has failed, instead of the old reading.
- The reading comes back on the display with the next good read.

Out of scope:

- Any change to what Apple Home shows. The fault status stays as it is.
- Showing the age of a reading.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `local-display`: new requirement that a failed sensor read is shown on the display.

## Impact

- `firmware/firmware.ino`: the display rendering and the failure path.
- The device must be flashed once.
