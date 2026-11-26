# Spec Delta

## REMOVED Requirements

### Requirement: Readings are buffered in a bounded backlog

**Reason**: The firmware no longer uploads readings. It reports to Apple Home through HomeKit instead.

**Migration**: None. Current values are read in the Home app. The dashboard in `climate-mono` no longer receives data from this sensor.

### Requirement: A full backlog drops the oldest reading

**Reason**: The firmware no longer uploads readings. It reports to Apple Home through HomeKit instead.

**Migration**: None. Current values are read in the Home app. The dashboard in `climate-mono` no longer receives data from this sensor.

### Requirement: Every reading carries its capture time

**Reason**: The firmware no longer uploads readings. It reports to Apple Home through HomeKit instead.

**Migration**: None. Current values are read in the Home app. The dashboard in `climate-mono` no longer receives data from this sensor.

### Requirement: Capture time is expressed as UTC in the payload

**Reason**: The firmware no longer uploads readings. It reports to Apple Home through HomeKit instead.

**Migration**: None. Current values are read in the Home app. The dashboard in `climate-mono` no longer receives data from this sensor.

### Requirement: Pending readings are delivered in batches

**Reason**: The firmware no longer uploads readings. It reports to Apple Home through HomeKit instead.

**Migration**: None. Current values are read in the Home app. The dashboard in `climate-mono` no longer receives data from this sensor.

### Requirement: A batch stays pending until it is accepted

**Reason**: The firmware no longer uploads readings. It reports to Apple Home through HomeKit instead.

**Migration**: None. Current values are read in the Home app. The dashboard in `climate-mono` no longer receives data from this sensor.

### Requirement: A delivered reading is identifiable for deduplication

**Reason**: The firmware no longer uploads readings. It reports to Apple Home through HomeKit instead.

**Migration**: None. Current values are read in the Home app. The dashboard in `climate-mono` no longer receives data from this sensor.
