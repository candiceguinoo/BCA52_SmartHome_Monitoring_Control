# Bathroom PIR Hardware Test

## 1. Test Information

| Item | Configuration |
|---|---|
| Room | Bathroom |
| Room ID | 2 |
| Device ID | `esp32-bathroom-01` |
| Board | ESP32 DevKit V1 |
| Framework | ESP-IDF 6.0.1 |
| Sensor | Passive Infrared (PIR) Sensor |
| DATA Pin | GPIO 18 |
| MQTT Broker | EMQX Cloud (TLS) |
| MQTT Topic | `smarthome/rooms/2/devices/esp32-bathroom-01/telemetry` |

## 2. Hardware Configuration and Wiring

The PIR sensor was connected to the Bathroom ESP32 to detect movement within its detection area.

### Wiring Connections

| PIR Sensor Pin | ESP32 Connection |
|---|---|
| VCC | 3.3V |
| GND | GND |
| OUT / DATA | GPIO 18 |

## 3. Testing Procedure

The PIR sensor was tested under two conditions to verify its ability to detect motion and recognize the absence of movement.

1. **No Motion:** The area in front of the PIR sensor was kept still, with no movement in its detection area.
2. **Motion Detected:** Movement was introduced by walking across the sensor's detection area.

The ESP32 monitored the PIR sensor output and displayed the motion status through the serial monitor. The corresponding sensor readings were also published to the EMQX Cloud MQTT broker.

## 4. Test Results

### A. No-Motion Detection

| Measurement | Observed Result |
|---|---|
| Serial Monitor | `Motion: NONE` |
| MQTT `motion_detected` | `false` |
| MQTT `pir_valid` | `true` |
| Result | PASS |

The PIR sensor correctly reported no motion when the detection area was kept still.

### B. Motion Detection

| Measurement | Observed Result |
|---|---|
| Serial Monitor | `Motion: DETECTED` |
| MQTT `motion_detected` | `true` |
| MQTT `pir_valid` | `true` |
| Result | PASS |

When movement was introduced across the sensor's detection area, the PIR sensor detected motion and reported the corresponding status through the serial monitor.

### Summary of Results

| Test Condition | Expected Output | Actual Output | Result |
|---|---|---|---|
| No Motion | `false` | `false` | PASS |
| Motion Detected | `true` | `true` | PASS |
| Sensor Validity | `true` | `true` | PASS |

## 5. MQTT Verification

The PIR sensor readings were successfully transmitted to the EMQX Cloud MQTT broker through a secure TLS connection.

### MQTT Configuration

| Item | Value |
|---|---|
| Broker | EMQX Cloud |
| Connection | MQTT over TLS |
| Room ID | 2 |
| Device ID | `esp32-bathroom-01` |
| Topic | `smarthome/rooms/2/devices/esp32-bathroom-01/telemetry` |
| QoS | 0 |

### Sample MQTT Payload – No Motion

```json
{
  "room_id": 2,
  "device_id": "esp32-bathroom-01",
  "timestamp_us": 173541474,
  "motion_detected": false,
  "pir_valid": true
}
```

### Sample MQTT Payload – Motion Detected

```json
{
  "room_id": 2,
  "device_id": "esp32-bathroom-01",
  "timestamp_us": 255141474,
  "motion_detected": true,
  "pir_valid": true
}
```

Both payloads were observed in MQTTX under the Bathroom telemetry topic. The serial monitor also confirmed successful MQTT publication through the message ID and `MQTT message published successfully` logs.

## 6. Conclusion

The Bathroom PIR hardware test successfully verified the sensor's ability to detect movement and recognize the absence of movement.

The sensor correctly reported `Motion: NONE` when no movement was present and `Motion: DETECTED` when movement was introduced. Both states were accurately reflected in the MQTT telemetry payloads, with `pir_valid` remaining `true`.

**Overall Result: PASS**

The Bathroom PIR sensor and its MQTT telemetry integration are functioning correctly.