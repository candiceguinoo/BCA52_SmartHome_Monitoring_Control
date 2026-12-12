# Bedroom PIR Hardware Test

## 1. Test Information

| Item | Details |
|---|---|
| Project | BCA52 Smart Home Monitoring and Control |
| Room | Bedroom |
| Room ID | 3 |
| Device ID | `esp32s3-bedroom-01` |
| Board | ESP32-S3 DevKitC-1 |
| Sensor | PIR Motion Sensor |
| DATA GPIO | GPIO 18 |
| Test Status | PASS |

## 2. Hardware Configuration

The Bedroom PIR sensor is configured to use GPIO 18 as its digital output pin.

### Wiring

| PIR Pin | ESP32-S3 Connection |
|---|---|
| VCC | Module-rated supply voltage |
| OUT | GPIO 18 |
| GND | GND |

The PIR output must remain within the ESP32-S3 GPIO input voltage limits. A suitable level shifter or voltage divider should be used if the module output exceeds 3.3V.

## 3. Test Procedure

1. Connect the PIR sensor to the Bedroom ESP32-S3.
2. Upload the Bedroom firmware.
3. Open the serial monitor at 115200 baud.
4. Allow the sensor to initialize and stabilize.
5. Stay away from the sensor's detection area to test the no-motion condition.
6. Observe the serial readings and verify that motion is reported as NONE.
7. Move across the sensor's detection area to test motion detection.
8. Observe whether the sensor reports DETECTED.
9. Verify both conditions through MQTT telemetry.

## 4. Test Results

### 4.1 No Motion

The sensor was tested while no movement was made within its detection area.

| Reading | Observed Result |
|---|---|
| Motion | NONE |
| PIR Valid | true |
| MQTT motion_detected | false |

Serial monitor output:

```text
Motion: NONE
PIR Valid: true
```

MQTT payload:

```json
{
  "room_id": 3,
  "device_id": "esp32s3-bedroom-01",
  "timestamp_us": 81711891,
  "temperature_c": 27.2,
  "humidity_percent": 80.9,
  "dht11_valid": true,
  "motion_detected": false,
  "pir_valid": true,
  "light_raw": 44,
  "light_percent": 1.07,
  "ldr_valid": true
}
```

### 4.2 Motion Detected

Movement was introduced within the PIR sensor's detection area.

| Reading | Observed Result |
|---|---|
| Motion | DETECTED |
| PIR Valid | true |
| MQTT motion_detected | true |

Serial monitor output:

```text
Motion: DETECTED
PIR Valid: true
```

MQTT payload:

```json
{
  "room_id": 3,
  "device_id": "esp32s3-bedroom-01",
  "timestamp_us": 112311891,
  "temperature_c": 27.3,
  "humidity_percent": 80.9,
  "dht11_valid": true,
  "motion_detected": true,
  "pir_valid": true,
  "light_raw": 40,
  "light_percent": 0.98,
  "ldr_valid": true
}
```

### 4.3 Summary of Results

| Test Item | Expected Result | Actual Result | Status |
|---|---|---|---|
| No-motion detection | Reports NONE | NONE | PASS |
| Motion detection | Reports DETECTED | DETECTED | PASS |
| Sensor validity | Valid sensor readings | `pir_valid: true` | PASS |
| MQTT no-motion telemetry | `motion_detected: false` | false | PASS |
| MQTT motion telemetry | `motion_detected: true` | true | PASS |
| MQTT publishing | Successful message delivery | Successfully published | PASS |

## 5. MQTT Verification

The Bedroom ESP32 successfully published PIR sensor readings to the MQTT broker.

**MQTT Topic:**

`smarthome/rooms/3/devices/esp32s3-bedroom-01/telemetry`

The MQTT payloads confirmed that the `motion_detected` field correctly changed between `false` and `true` depending on the sensor's detection state.

Both messages were successfully published, confirming that PIR readings were transmitted through the MQTT connection.

## 6. Conclusion

The Bedroom PIR hardware test was successful. The sensor correctly detected both motion and no-motion conditions. The `pir_valid` field remained true, and the corresponding `motion_detected` values were correctly reflected in MQTT telemetry.

**Overall Hardware Test Result: PASS**