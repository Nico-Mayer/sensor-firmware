# Spec Delta

## ADDED Requirements

### Requirement: The display shows a sensor error

While the most recent sensor read has failed, the display SHALL show the text "Sensor error" instead of a reading. It SHALL show the reading again after the next successful read. This also applies when the sensor has never been read successfully since power-up.

#### Scenario: Sensor stops answering

- **GIVEN** the display is on and shows a reading
- **WHEN** a sensor read fails
- **THEN** the display shows "Sensor error" and no temperature or humidity

#### Scenario: Sensor recovers

- **GIVEN** the display shows "Sensor error"
- **WHEN** a sensor read succeeds
- **THEN** the display shows the new temperature and humidity

#### Scenario: Sensor missing at power-up

- **WHEN** the device starts and the first sensor read fails
- **THEN** the display shows "Sensor error" instead of staying blank

#### Scenario: Display turned on during a fault

- **GIVEN** the display is off and the most recent sensor read has failed
- **WHEN** the button turns the display on
- **THEN** the display shows "Sensor error"
