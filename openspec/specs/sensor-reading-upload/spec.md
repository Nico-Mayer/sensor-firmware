# sensor-reading-upload Specification

## Purpose

Defines how the ESP32 sensor firmware buffers climate readings that cannot be delivered immediately, how each reading records the moment it was measured, and the shape of the JSON payload posted to the ingest endpoint.

## Requirements

### Requirement: Readings are buffered in a bounded backlog

The firmware SHALL retain readings that have not yet been accepted by the ingest endpoint in a first-in-first-out backlog with a fixed maximum capacity. The capacity SHALL be fixed at build time and its storage allocated once during startup, so the worst-case memory used by the backlog is known before the device runs and does not grow with the length of an outage.

The firmware SHALL NOT allocate memory per reading, per retry, or per upload attempt.

#### Scenario: Readings survive a delivery outage

- **WHEN** the ingest endpoint is unreachable for 10 consecutive measurement intervals
- **AND** the backlog capacity is at least 10 readings
- **THEN** all 10 readings are still pending
- **AND** all 10 are delivered once the endpoint becomes reachable again, each with the capture time it was measured at

#### Scenario: Memory use does not grow with outage length

- **WHEN** the ingest endpoint is unreachable for longer than the backlog can hold
- **THEN** the memory used by the backlog stays at its startup value
- **AND** the device keeps measuring and keeps its free heap stable

### Requirement: A full backlog drops the oldest reading

When a new reading is taken and the backlog is at capacity, the firmware SHALL discard the oldest pending reading to admit the new one, and SHALL report the discard on the serial log including the count of readings dropped.

The firmware SHALL NOT discard the newest reading, and SHALL NOT block measurement or display updates because the backlog is full.

#### Scenario: Oldest reading is evicted

- **GIVEN** a backlog at capacity holding readings R1 (oldest) through Rn (newest)
- **WHEN** a new reading Rn+1 is taken and cannot be sent
- **THEN** R1 is discarded
- **AND** the backlog holds R2 through Rn+1
- **AND** the serial log reports the drop

#### Scenario: Measurement continues while backlog is full

- **GIVEN** a backlog at capacity
- **WHEN** the next measurement interval elapses
- **THEN** the sensor is read, the display is updated, and the new reading enters the backlog

### Requirement: Every reading carries its capture time

Each reading SHALL record the moment it was measured, independent of when it is transmitted. The recorded capture time SHALL NOT change if the reading is retried, batched, or delayed by an outage.

The capture time SHALL be derived from a monotonic time base taken at the instant the sensor value is read, so a later correction of the device wall clock resolves all pending readings consistently rather than distorting their relative order or spacing.

#### Scenario: Retried reading keeps its original capture time

- **GIVEN** a reading measured at time T
- **WHEN** the first upload attempt fails and a later attempt 20 minutes after T succeeds
- **THEN** the delivered `capturedAt` is T, not the time of the successful attempt

#### Scenario: Relative spacing is preserved across a wall clock correction

- **GIVEN** three readings measured 60 seconds apart while the device wall clock is not yet synchronized
- **WHEN** the wall clock is synchronized and the readings are delivered
- **THEN** their `capturedAt` values are 60 seconds apart, in the order they were measured

### Requirement: Capture time is expressed as UTC in the payload

Every reading object in the payload SHALL include a required `capturedAt` field: an ISO 8601 timestamp in UTC with second precision and a `Z` suffix, for example `2026-09-01T18:04:05Z`.

The firmware SHALL NOT emit a reading whose `capturedAt` it cannot determine. Until the device wall clock is known to be valid, readings SHALL remain in the backlog rather than being sent with a guessed or zero timestamp.

#### Scenario: Payload shape

- **WHEN** the firmware posts pending readings
- **THEN** the request body is `{"readings":[ ... ]}`
- **AND** each element contains `room`, `sensor`, `temperature`, `humidity` and `capturedAt`

#### Scenario: No wall clock yet

- **GIVEN** the device has booted and has not yet obtained a valid wall clock
- **WHEN** readings are measured
- **THEN** they accumulate in the backlog and no upload is attempted
- **AND** the serial log reports that the clock is not yet available

#### Scenario: Backlog is resolved after the clock becomes valid

- **GIVEN** readings measured before the wall clock became valid
- **WHEN** the wall clock becomes valid
- **THEN** those readings are delivered with `capturedAt` values reconstructed from their monotonic capture instants

### Requirement: Pending readings are delivered in batches

The firmware SHALL send pending readings in capture order, oldest first, up to a fixed maximum number of readings per request. The serialized request body SHALL fit in a bounded buffer sized for that maximum; the firmware SHALL reduce the batch rather than exceed the buffer.

#### Scenario: Backlog drains in order

- **GIVEN** 25 pending readings and a maximum batch size of 10
- **WHEN** the endpoint becomes reachable and accepts each request
- **THEN** the firmware sends 10, then 10, then 5, each request carrying readings in capture order

#### Scenario: Request body stays within its buffer

- **WHEN** the firmware serializes the largest batch it permits
- **THEN** the body fits the bounded payload buffer without truncation

### Requirement: A batch stays pending until it is accepted

A batch SHALL be removed from the backlog only after the endpoint returns a 2xx status. On any non-2xx status, transport error, or timeout, the whole batch SHALL remain pending and be retried after the retry interval, still in capture order.

#### Scenario: Rejected batch stays pending

- **GIVEN** a batch of 10 readings sent to the endpoint
- **WHEN** the endpoint responds with HTTP 500
- **THEN** none of the 10 are discarded
- **AND** the same 10 are retried, oldest first, after the retry interval

### Requirement: A delivered reading is identifiable for deduplication

Because a batch can be re-sent after a response is lost, the same reading may be delivered more than once. The payload SHALL let a consumer recognize a repeat: the combination of `room`, `sensor` and `capturedAt` SHALL identify a reading uniquely.

#### Scenario: Repeated delivery is recognizable

- **GIVEN** a batch that the endpoint processed but whose response never reached the device
- **WHEN** the firmware retries that batch
- **THEN** the retried reading objects are byte-identical to the first delivery for `room`, `sensor` and `capturedAt`
