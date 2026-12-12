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
| Test Duration | Approximately 3 minutes and 24 seconds |
| Test Status | PARTIAL PASS |

## 2. Hardware Configuration

The DHT11 sensor is configured to use GPIO 4 as its data pin.

### Wiring

| DHT11 Pin | ESP32-S3 Connection |
|---|---|
| VCC | 3.3V |
| DATA | GPIO 4 |
| GND | GND |

### Firmware Configuration

| Configuration | Value |
|---|---|
| PlatformIO Environment | `bedroom` |
| Board | `esp32-s3-devkitc-1` |
| Room ID | `3` |
| Device ID | `esp32s3-bedroom-01` |
| DHT11 DATA GPIO | `GPIO_NUM_4` |
| Serial Monitor Baud Rate | 115200 |

## 3. Test Procedure

1. Connected the DHT11 sensor to the ESP32-S3.
2. Built and uploaded the Bedroom firmware.
3. Opened the serial monitor at 115200 baud.
4. Confirmed the correct Room ID and Device ID.
5. Observed temperature and humidity readings over approximately 3 minutes and 24 seconds.
6. Checked for intermittent sensor read errors and recovery.
7. Connected MQTTX to the EMQX broker using a separate client ID.
8. Subscribed to the Bedroom telemetry topic and verified the received sensor data.

## 4. Test Results

| Test Item | Expected Result | Actual Result | Status |
|---|---|---|---|
| Device configuration | Correct Bedroom identity and GPIO configuration | Room ID 3, device ID `esp32s3-bedroom-01`, DHT11 DATA GPIO 4 | PASS |
| Temperature reading | Valid temperature values | 27.1–27.6°C | PASS |
| Humidity reading | Valid humidity values | 77.3–83.4% | PASS |
| Consecutive readings | Valid readings across repeated sampling cycles | Most readings were valid, but three intermittent timeouts occurred | PARTIAL PASS |
| Sensor recovery | Reading resumes after a failed sample | Valid readings resumed after each timeout | PASS |
| MQTT telemetry | Sensor readings published to the correct topic | MQTT publishing succeeded and MQTTX received Bedroom telemetry | PASS |

### Observed DHT11 Read Errors

Three intermittent timeout errors occurred during the observation:

| Approximate Runtime | Diagnostic Message |
|---|---|
| 16.619 seconds | `Timeout: waiting for bit 36 HIGH` |
| 67.619 seconds | `Timeout: waiting for bit 36 LOW` |
| 169.609 seconds | `Timeout: waiting for bit 35 LOW` |

After each failed reading, the sensor successfully returned valid temperature and humidity values in subsequent sampling cycles.

### Observed Readings

| Measurement | Observed Range |
|---|---:|
| Temperature | 27.1–27.6°C |
| Humidity | 77.3–83.4% |

The readings demonstrate that the DHT11 can provide usable measurements, although occasional communication timeouts remain.

## 5. MQTT Verification

### MQTT Configuration

| Item | Value |
|---|---|
| Broker | EMQX Cloud |
| Protocol | Secure MQTT over WebSocket (WSS) |
| MQTTX Port | 8084 |
| Subscription Topic | `smarthome/rooms/3/devices/esp32s3-bedroom-01/telemetry` |
| QoS | 0 |

MQTTX successfully received telemetry from the Bedroom ESP32-S3.

### Verified MQTT Payload

A received MQTTX message contained the following values:

```json
{
  "room_id": 3,
  "device_id": "esp32s3-bedroom-01",
  "timestamp_us": 112131891,
  "temperature_c": 27.0,
  "humidity_percent": 83.4,
  "dht11_valid": true,
  "motion_detected": false,
  "pir_valid": true,
  "light_raw": 61,
  "light_percent": 1.49,
  "ldr_valid": true
}
```

The serial monitor also confirmed successful MQTT publishing through the message:

`MQTT message published successfully`

The device published telemetry to the expected Bedroom topic, and MQTTX received the device telemetry.

## 6. Conclusion

The Bedroom DHT11 sensor successfully provided temperature and humidity readings through the ESP32-S3 using GPIO 4. During approximately 3 minutes and 24 seconds of observation, temperature readings ranged from 27.1°C to 27.6°C, while humidity readings ranged from 77.3% to 83.4%.

Three intermittent communication timeouts were recorded. However, the sensor recovered after each failed reading and continued providing valid measurements. MQTT telemetry publishing was also successful, and the Bedroom data was received through MQTTX.

The sensor is operational, but its occasional read timeouts indicate that communication reliability can still be improved.

**Overall Hardware Test Result: PARTIAL PASS**