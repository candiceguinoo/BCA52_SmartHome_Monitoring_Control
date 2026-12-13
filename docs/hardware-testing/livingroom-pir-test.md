# Living Room PIR Hardware Test

## 1. Test Configuration

| Item | Configuration |
|---|---|
| Room | Living Room |
| Room ID | 4 |
| Device ID | `esp32s3-livingroom-01` |
| Development Board | ESP32-S3 DevKitC-1 |
| Framework | ESP-IDF |
| Sensor | HW-416-B PIR Motion Sensor |
| PIR DATA GPIO | GPIO18 |
| MQTT Topic | `smarthome/rooms/4/devices/esp32s3-livingroom-01/telemetry` |

## 2. Wiring Configuration

The PIR sensor was connected to the ESP32-S3 using the following connections:

| PIR Sensor Pin | ESP32-S3 Connection |
|---|---|
| VCC | Sensor supply voltage |
| OUT / DATA | GPIO18 |
| GND | GND |

## 3. Test Procedure

The PIR sensor was tested by observing its motion detection output through the serial monitor and MQTT telemetry.

The following conditions were monitored:

1. **No-motion condition:** The sensor was observed while the detection area was kept undisturbed.
2. **Motion detection:** Changes in the PIR output were monitored through the serial readings.
3. **MQTT verification:** The published telemetry was checked to confirm that the motion state and PIR validity were transmitted.

The PIR sensitivity was adjusted during troubleshooting because the sensor initially remained in the detected state.

## 4. Test Results

### 4.1 PIR State Monitoring

After adjusting the sensor sensitivity, the serial monitor showed both `NONE` and `DETECTED` states.

Observed readings:

| Approximate Time | Motion State |
|---|---|
| 6–21 seconds | NONE |
| 26 seconds | DETECTED |
| 31–42 seconds | NONE |
| 47 seconds | DETECTED |
| 52 seconds | NONE |
| 57 seconds | DETECTED |
| 62 seconds | NONE |
| 67 seconds | DETECTED |
| 72–77 seconds | NONE |

The readings confirmed that the PIR output was no longer continuously reporting motion.

However, intermittent `DETECTED` states were observed during the monitoring period. The cause of these intermittent detections was not conclusively established.

### 4.2 No-Motion MQTT Verification

The ESP32-S3 successfully published the no-motion state to the MQTT broker.

Representative MQTT payload:

```json
{
  "room_id": 4,
  "device_id": "esp32s3-livingroom-01",
  "timestamp_us": 20602201,
  "temperature_c": 23.0,
  "humidity_percent": 46.0,
  "dht11_valid": true,
  "motion_detected": false,
  "pir_valid": true,
  "light_raw": 79,
  "light_percent": 1.93,
  "ldr_valid": true
}
```

Another successful no-motion MQTT payload was observed:

```json
{
  "room_id": 4,
  "device_id": "esp32s3-livingroom-01",
  "timestamp_us": 30801889,
  "temperature_c": 23.0,
  "humidity_percent": 45.0,
  "dht11_valid": true,
  "motion_detected": false,
  "pir_valid": true,
  "light_raw": 47,
  "light_percent": 1.15,
  "ldr_valid": true
}
```

Both payloads confirmed:

- `motion_detected` was `false`.
- `pir_valid` was `true`.
- MQTT message publishing was successful.

### 4.3 MQTT Motion Detection

The serial monitor showed intermittent `Motion: DETECTED` readings. However, a corresponding MQTT payload with `motion_detected: true` was not captured in the available test evidence.

Therefore, successful MQTT transmission of the detected state remains to be verified.

## 5. MQTT Verification

The ESP32-S3 successfully connected to the EMQX MQTT broker and published telemetry to:

```text
smarthome/rooms/4/devices/esp32s3-livingroom-01/telemetry
```

The no-motion state was successfully verified through MQTT. The PIR validity field remained `true` in the captured payloads.

## 6. Test Summary

| Test Item | Result |
|---|---|
| PIR Initialization | PASS |
| No-Motion State | PASS |
| Motion State Changes | PARTIAL PASS |
| PIR Validity | PASS |
| MQTT No-Motion Telemetry | PASS |
| MQTT Detected-State Telemetry | Not Yet Verified |
| Consistent No-Motion Behavior | Needs Further Testing |

## 7. Conclusion

The Living Room HW-416-B PIR sensor was successfully initialized and tested with the ESP32-S3 DevKitC-1 using GPIO18.

After adjusting the sensor sensitivity, the PIR output changed between `NONE` and `DETECTED` instead of remaining continuously in the detected state. The ESP32-S3 also successfully published no-motion readings to the EMQX MQTT broker, with `pir_valid` reported as `true`.

However, intermittent motion detections were observed during the monitoring period, and a corresponding MQTT payload for the detected state was not captured in the available evidence.

Further testing is needed to confirm consistent no-motion behavior and successful MQTT transmission of detected motion.

**Overall Result: PARTIAL PASS**