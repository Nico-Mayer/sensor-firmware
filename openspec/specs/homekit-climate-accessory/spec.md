# homekit-climate-accessory Specification

## Purpose
Defines how the sensor appears in Apple Home: how it is paired, which values it exposes, how often they are refreshed and what happens when the sensor cannot be read.

## Requirements

### Requirement: The sensor is a HomeKit accessory

The firmware SHALL present itself on the local WiFi network as one HomeKit accessory that exposes a temperature sensor and a humidity sensor. It SHALL be usable from Apple Home without a bridge, a cloud service or any other device.

#### Scenario: Accessory is found

- **GIVEN** a device that is flashed, powered and connected to WiFi, and not yet paired
- **WHEN** a user adds an accessory in the Home app on the same network
- **THEN** the sensor is offered as an accessory to add

#### Scenario: Both values are shown

- **WHEN** the paired accessory is opened in the Home app
- **THEN** it shows a temperature in degrees Celsius and a relative humidity in percent

### Requirement: Pairing uses a setup code from the secrets header

The accessory SHALL be paired with the eight digit setup code that the developer set in the secrets header. The firmware SHALL NOT fall back to a code that is published in library documentation.

#### Scenario: Correct code pairs

- **WHEN** a user enters the configured setup code while adding the accessory
- **THEN** pairing succeeds and the accessory appears in the chosen room

#### Scenario: Wrong code is refused

- **WHEN** a user enters a different setup code
- **THEN** pairing fails and the accessory is not added

### Requirement: Pairing survives a restart

The accessory SHALL keep its pairing across power loss and reset, so the user does not have to add it again.

#### Scenario: Power cycle

- **GIVEN** a paired accessory
- **WHEN** the device loses power and starts again
- **THEN** the Home app shows it as reachable again without a new pairing

### Requirement: Readings are refreshed every minute

The firmware SHALL read the sensor once every 60 seconds and publish the new temperature and humidity to HomeKit. Temperatures below 0 degrees Celsius SHALL be reported as measured, not clamped to 0.

#### Scenario: Value follows the room

- **GIVEN** a paired accessory
- **WHEN** the room temperature changes
- **THEN** the Home app shows the new value within about one minute

#### Scenario: Negative temperature

- **WHEN** the sensor measures -5.2 degrees Celsius
- **THEN** HomeKit reports a value below zero

### Requirement: A failed sensor read is reported as a fault

When the sensor cannot be read or returns a value that is not a number, the firmware SHALL keep the last good values, SHALL mark both sensors as faulty in HomeKit, and SHALL try again after 10 seconds. The fault SHALL clear with the next good read.

#### Scenario: Sensor disconnected

- **GIVEN** a paired accessory with good readings
- **WHEN** the sensor stops answering
- **THEN** HomeKit reports a fault for the temperature and the humidity sensor
- **AND** the serial log names the failure

#### Scenario: Sensor recovers

- **GIVEN** an accessory that reports a fault
- **WHEN** a later read succeeds
- **THEN** the fault is cleared and the new values are published

### Requirement: The device recovers from a WiFi outage

The firmware SHALL reconnect to WiFi by itself after the network was unavailable. Sensor reads and the display SHALL keep working while WiFi is down.

#### Scenario: Router restart

- **GIVEN** a paired accessory
- **WHEN** the WiFi network goes away and comes back
- **THEN** the accessory becomes reachable in the Home app again without a manual reset

#### Scenario: Display works offline

- **WHEN** WiFi is unavailable
- **THEN** the display still shows a fresh reading every minute
