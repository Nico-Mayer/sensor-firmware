# dev-environment Specification

## Purpose

Defines the developer interface of this firmware repository: which tasks build, flash and monitor the sensor, how the toolchain is pinned, where secrets live, and how the serial port is resolved.

## Requirements

### Requirement: Firmware tasks are run through mise

The repository SHALL expose tasks through mise to install the firmware toolchain, compile the sketch, flash the device and monitor its serial output. Each task SHALL give the same result when started from the repository root or from any directory inside it.

#### Scenario: Tasks are listed

- **WHEN** a developer runs `mise tasks ls` in the repository
- **THEN** the toolchain install, compile, flash and monitor tasks are listed with a description

#### Scenario: Task runs from a nested directory

- **WHEN** a developer runs the compile task from inside `firmware/`
- **THEN** it compiles the same sketch into the same build directory as when run from the repository root

### Requirement: Firmware tasks work on Windows and macOS

Every firmware task SHALL run on Windows with Git Bash installed and on macOS, with no change to the task definitions and no operating system specific setup step.

#### Scenario: Compile on Windows

- **WHEN** a developer runs the compile task on Windows after the toolchain install task has finished
- **THEN** the sketch compiles and the task exits with status 0

#### Scenario: Compile on macOS

- **WHEN** a developer runs the compile task on macOS after the toolchain install task has finished
- **THEN** the sketch compiles and the task exits with status 0

### Requirement: The firmware toolchain is pinned to exact versions

The Arduino CLI, the ESP32 board core and every Arduino library the sketch needs SHALL each be pinned to an exact version in the repository, in exactly one place.

#### Scenario: Reproducible toolchain

- **WHEN** two developers run the toolchain install task on clean machines
- **THEN** both get the same Arduino CLI, ESP32 core and library versions

#### Scenario: No floating version

- **WHEN** the firmware toolchain pins are inspected
- **THEN** none of them is a range or `latest`

### Requirement: Network credentials are never committed

The firmware SHALL read its WiFi credentials and its HomeKit setup code from a gitignored secrets header. A committed example of that header SHALL list every value a developer must fill in.

#### Scenario: Secrets header is ignored

- **WHEN** a populated `firmware/arduino_secrets.h` exists and the repository status is checked
- **THEN** the header is not listed as a candidate for commit
- **AND** `firmware/arduino_secrets.h.example` is tracked

#### Scenario: Missing secrets header

- **WHEN** a developer runs the compile task with no secrets header present
- **THEN** the task fails with a message that names the missing header
- **AND** `mise install` still succeeds on that checkout

### Requirement: Compilation skips unchanged work

The compile task SHALL declare its source files and build output so that a repeated run with no source change does not start the compiler.

#### Scenario: Repeated compile is skipped

- **WHEN** the compile task runs twice with no change to the sketch or its headers
- **THEN** the second run does not start the compiler

#### Scenario: Source change triggers a compile

- **WHEN** the sketch is changed after a successful compile and the compile task runs again
- **THEN** the compiler runs

### Requirement: The serial port is detected with an override

The flash and monitor tasks SHALL use the port given in the `ESP_PORT` environment variable when it is set. Otherwise they SHALL use the first USB serial port found. When no port can be resolved, they SHALL exit non-zero before calling the flashing or monitor tool.

#### Scenario: Port detected

- **WHEN** one ESP32 is connected over USB and `ESP_PORT` is not set
- **THEN** the flash and monitor tasks target that device

#### Scenario: Override wins

- **WHEN** `ESP_PORT` is set
- **THEN** the flash and monitor tasks target that port even if other USB serial ports are present

#### Scenario: No device connected

- **WHEN** no USB serial port is present and `ESP_PORT` is not set
- **AND** a developer runs the flash task
- **THEN** the task exits non-zero without calling the flashing tool
- **AND** the message says no port was found and names `ESP_PORT`

### Requirement: The serial monitor is interactive

The monitor task SHALL be connected directly to the terminal, so device output appears as it is produced and typed input reaches the device.

#### Scenario: Monitor is usable

- **WHEN** a developer runs the monitor task with the device connected
- **THEN** device log lines appear live
- **AND** keystrokes typed by the developer reach the device
