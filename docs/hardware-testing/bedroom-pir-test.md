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
| Test Status | PENDING |

## 2. Hardware Configuration

The PIR motion sensor is configured to use GPIO 18 as its digital data input.

### Wiring

| PIR Pin | ESP32-S3 Connection |
|---|---|
| VCC | Sensor-rated supply voltage |
| DATA/OUT | GPIO 18 |
| GND | GND |

**Note:** Check the PIR module's rated supply voltage and output logic level before connecting it to the ESP32-S3. Ensure the DATA output does not exceed the ESP32-S3 GPIO input voltage limit.

## 3. Test Procedure

The following tests will be performed once the Bedroom hardware is available:

1. Connect the PIR sensor to the ESP32-S3.
2. Upload the Bedroom firmware.
3. Open the serial monitor at 115200 baud.
4. Allow the PIR sensor to complete its initial stabilization period.
5. Observe the sensor output while no motion is present.
6. Move in front of the sensor and check for motion detection.
7. Move away and observe whether the sensor returns to the no-motion state.
8. Verify the motion readings in MQTT telemetry.

## 4. Test Results

| Test Item | Expected Result | Actual Result | Status |
|---|---|---|---|
| Sensor initialization | Successful initialization | Not yet tested | PENDING |
| No-motion detection | `motion_detected: false` | Not yet tested | PENDING |
| Motion detection | `motion_detected: true` | Not yet tested | PENDING |
| Sensor validity | `pir_valid: true` | Not yet tested | PENDING |
| MQTT telemetry | Motion state published successfully | Not yet tested | PENDING |

## 5. MQTT Verification

Expected MQTT topic:

`smarthome/rooms/3/devices/esp32s3-bedroom-01/telemetry`

The `motion_detected` and `pir_valid` fields will be checked after physical testing.

## 6. Conclusion

The Bedroom PIR sensor is configured to use GPIO 18 on the ESP32-S3 DevKitC-1. The Bedroom firmware successfully compiles.

Physical motion detection and MQTT telemetry verification remain pending until the Bedroom hardware is available.

**Overall Hardware Test Result: PENDING**