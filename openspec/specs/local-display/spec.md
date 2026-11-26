# local-display Specification

## Purpose
Defines what the built-in OLED shows and how the button turns the display on and off, independent of any network connection.

## Requirements

### Requirement: The display shows the latest reading

After every successful sensor read, the display SHALL show the temperature in degrees Celsius and the relative humidity in percent, each with one decimal place.

#### Scenario: New reading

- **WHEN** the sensor is read and the display is on
- **THEN** the display shows the new temperature and humidity

#### Scenario: No display fitted

- **WHEN** the display is not found at startup
- **THEN** the firmware reports it on the serial log and keeps measuring and serving HomeKit

### Requirement: The button turns the display on and off

A press of the button SHALL toggle the display between on and off. The display SHALL start on after power-up. A single press SHALL toggle once, even when the contact bounces. When the display is turned on, it SHALL show the latest reading at once.

#### Scenario: Turn off

- **GIVEN** the display is on
- **WHEN** the button is pressed
- **THEN** the display goes dark
- **AND** measuring and HomeKit continue unchanged

#### Scenario: Turn on

- **GIVEN** the display is off
- **WHEN** the button is pressed
- **THEN** the display lights up and shows the latest reading

### Requirement: The button stays responsive

A button press SHALL take effect within a quarter of a second, also while the firmware is connecting to WiFi or serving HomeKit.

#### Scenario: Press during WiFi connect

- **WHEN** the button is pressed while the device is still connecting to WiFi
- **THEN** the display toggles within a quarter of a second
