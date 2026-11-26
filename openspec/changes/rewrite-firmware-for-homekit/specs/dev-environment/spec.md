# Spec Delta

## MODIFIED Requirements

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
