# Bedroom DHT11 Hardware Test

## 1. Test Information

| Item | Details |
|---|---|
| Project | BCA52 Smart Home Monitoring and Control |
| Room | Bedroom |
| Room ID | 3 |
| Device ID | `esp32s3-bedroom-01` |
| Board | ESP32-S3 DevKitC-1 |
| Sensor | DHT11 |
| DATA GPIO | GPIO 4 |
| Test Status | PENDING |

## 2. Hardware Configuration

The DHT11 sensor is configured to use GPIO 4 as its data pin.

### Wiring

| DHT11 Pin | ESP32-S3 Connection |
|---|---|
| VCC | 3.3V |
| DATA | GPIO 4 |
| GND | GND |

## 3. Test Procedure

The following tests will be performed once the Bedroom hardware is available:

1. Connect the DHT11 sensor to the ESP32-S3.
2. Upload the Bedroom firmware.
3. Open the serial monitor at 115200 baud.
4. Check whether the DHT11 initializes successfully.
5. Observe temperature and humidity readings.
6. Check whether readings remain valid across consecutive sampling cycles.
7. Verify the sensor readings in the corresponding MQTT telemetry topic.

## 4. Test Results

| Test Item | Expected Result | Actual Result | Status |
|---|---|---|---|
| Sensor initialization | Successful initialization | Pending hardware testing | PENDING |
| Temperature reading | Valid temperature value | Not yet tested | PENDING |
| Humidity reading | Valid humidity value | Not yet tested | PENDING |
| Consecutive readings | Consistent valid readings | Not yet tested | PENDING |
| MQTT telemetry | DHT11 values published successfully | Not yet tested | PENDING |

## 5. MQTT Verification

Expected MQTT topic:

`smarthome/rooms/3/devices/esp32s3-bedroom-01/telemetry`

MQTT verification will be completed after the physical Bedroom hardware is available.

## 6. Conclusion

The Bedroom DHT11 configuration is defined in the project firmware, and the Bedroom environment successfully compiles for the ESP32-S3 DevKitC-1.

Physical sensor operation and MQTT telemetry verification remain pending until the Bedroom hardware is available.

**Overall Hardware Test Result: PENDING**