# Kitchen PIR Hardware Test

## Test Configuration

| Component | Configuration |
|---|---|
| Sensor | Passive Infrared (PIR) Motion Sensor |
| Microcontroller | ESP32 DevKit V1 |
| DATA Pin | GPIO18 |
| Room ID | 1 |
| Device ID | esp32-kitchen-01 |

## Wiring Configuration

The PIR motion sensor was connected to the Kitchen ESP32.

- VCC was connected to the appropriate power supply.
- OUT / DATA was connected to GPIO18.
- GND was connected to ESP32 GND.

## Testing Procedure

The PIR sensor was tested to verify its ability to detect movement and return to its normal state when no movement was present.

1. The ESP32 was powered on.
2. The PIR sensor was allowed to stabilize.
3. Movement was introduced within the sensor's detection area.
4. The Serial Monitor was checked for `Motion: DETECTED`.
5. Movement was stopped, and the sensor was observed for its return to `Motion: NONE`.

## Test Results

| Test Condition | Observed Result | Status |
|---|---|---|
| PIR initialization | PIR sensor initialized successfully | PASS |
| Movement detection | Motion: DETECTED | PASS |
| No movement | Motion: NONE | PASS |
| Sensor validity | `pir_valid: true` | PASS |
| MQTT transmission | Successfully published telemetry | PASS |

## MQTT Verification

The PIR readings were verified through MQTT telemetry using the following topic:

`smarthome/rooms/1/devices/esp32-kitchen-01/telemetry`

The following JSON fields were checked:

- `motion_detected` – Indicates whether movement was detected.
- `pir_valid` – Indicates whether the PIR sensor reading was valid.

During movement detection, `motion_detected` was `true`. After movement stopped, it returned to `false`. The `pir_valid` field remained `true`.

Both states were successfully transmitted through MQTT.

## Conclusion

The PIR motion sensor successfully detected movement and returned to its normal state when no movement was present. The ESP32 correctly read the sensor through GPIO18 and successfully transmitted the motion status through MQTT.

**Test Result: PASS**

The PIR hardware, GPIO configuration, motion detection, and MQTT telemetry were verified successfully.