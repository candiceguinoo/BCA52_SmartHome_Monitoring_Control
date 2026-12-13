# Four-Room MQTT Telemetry Integration Test

## 1. Test Overview

This test verifies the MQTT communication and sensor telemetry publishing of all four ESP32 devices in the Smart Home Monitoring and Control system.

Each device publishes its sensor readings to the MQTT broker using its assigned room ID and device ID.

| Item | Details |
|---|---|
| Project | BCA52 Smart Home Monitoring and Control |
| Test Type | MQTT Integration Testing |
| MQTT Broker | EMQX Cloud |
| MQTT Client | MQTTX |
| Number of Devices | 4 |
| Test Result | PASS |

## 2. Device Configuration

The system consists of four ESP32 devices assigned to different rooms.

| Room | Room ID | Device ID | Board |
|---|---:|---|---|
| Kitchen | 1 | `esp32-kitchen-01` | ESP32 DevKit V1 |
| Bathroom | 2 | `esp32-bathroom-01` | ESP32 DevKit V1 |
| Bedroom | 3 | `esp32s3-bedroom-01` | ESP32-S3 DevKitC-1 |
| Living Room | 4 | `esp32s3-livingroom-01` | ESP32-S3 DevKitC-1 |

## 3. MQTT Topic Configuration

Each ESP32 device publishes sensor telemetry using the following topic structure:

`smarthome/rooms/{room_id}/devices/{device_id}/telemetry`

The individual telemetry topics are:

**Kitchen**
```text
smarthome/rooms/1/devices/esp32-kitchen-01/telemetry
```

**Bathroom**
```text
smarthome/rooms/2/devices/esp32-bathroom-01/telemetry
```

**Bedroom**
```text
smarthome/rooms/3/devices/esp32s3-bedroom-01/telemetry
```

**Living Room**
```text
smarthome/rooms/4/devices/esp32s3-livingroom-01/telemetry
```

MQTTX was used to monitor the incoming telemetry messages from the four devices.

## 4. Testing Procedure

1. Connected all four ESP32 devices to their respective hardware configurations.
2. Powered on all four ESP32 boards.
3. Established the MQTTX connection to the EMQX Cloud broker.
4. Opened the telemetry subscriptions for the four room devices.
5. Monitored the incoming MQTT messages in MQTTX.
6. Verified that each message contained the correct room ID and device ID.
7. Checked the sensor readings and validity fields in the received JSON payloads.
8. Observed telemetry messages from all four rooms during the test.

## 5. Actual Test Results

The following results were observed in MQTTX:

| Room | Room ID | Device ID | Telemetry Received | Status |
|---|---:|---|---|---|
| Kitchen | 1 | `esp32-kitchen-01` | Yes | PASS |
| Bathroom | 2 | `esp32-bathroom-01` | Yes | PASS |
| Bedroom | 3 | `esp32s3-bedroom-01` | Yes | PASS |
| Living Room | 4 | `esp32s3-livingroom-01` | Yes | PASS |

### 5.1 Sensor Data Verification

The received MQTT JSON payloads contained the following sensor fields:

- `temperature_c`
- `humidity_percent`
- `dht11_valid`
- `motion_detected`
- `pir_valid`
- `light_raw`
- `light_percent`
- `ldr_valid`

The displayed telemetry messages showed valid sensor status fields:

| Sensor | JSON Validity Field | Observed Result |
|---|---|---|
| DHT11 | `dht11_valid` | `true` |
| PIR | `pir_valid` | `true` |
| LDR | `ldr_valid` | `true` |

### 5.2 MQTT Message Verification

The received messages confirmed that:

- Each device published to its assigned MQTT telemetry topic.
- The room IDs matched the corresponding device configurations.
- The device IDs were correctly included in the JSON payloads.
- Sensor readings were successfully transmitted to the MQTT broker.

## 6. Test Evidence

The following MQTTX screenshots serve as evidence of the integration test:

| Evidence | Description |
|---|---|
| Screenshot 1 | Shows MQTT telemetry messages from the Kitchen, Bathroom, and Living Room devices. |
| Screenshot 2 | Shows MQTT telemetry messages from the Kitchen, Bedroom, and Living Room devices. |

The screenshots demonstrate successful telemetry reception from all four room devices during the test.

## 7. Verification Summary

| Verification Item | Result |
|---|---|
| Kitchen MQTT telemetry | PASS |
| Bathroom MQTT telemetry | PASS |
| Bedroom MQTT telemetry | PASS |
| Living Room MQTT telemetry | PASS |
| Correct room identification | PASS |
| Correct device identification | PASS |
| Sensor validity fields | PASS |
| Four-room MQTT integration | PASS |

## 8. Conclusion

The four-room MQTT telemetry integration test was successfully completed.

All four ESP32 devices successfully published their sensor readings to the EMQX Cloud MQTT broker. MQTTX confirmed that the telemetry messages contained the expected room IDs, device IDs, sensor readings, and validity fields.

The test demonstrates successful MQTT communication and telemetry integration across the Kitchen, Bathroom, Bedroom, and Living Room environments.

**Overall Four-Room MQTT Telemetry Integration Result: PASS**

This test confirms successful telemetry reception during the captured test period. Long-duration operation and automatic reconnection after network interruptions require separate verification.