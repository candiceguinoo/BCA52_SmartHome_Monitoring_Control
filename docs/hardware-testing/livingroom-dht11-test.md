# Living Room DHT11 Hardware Test

## 1. Test Overview

| Item | Details |
|---|---|
| Room | Living Room |
| Room ID | 4 |
| Device ID | `esp32s3-livingroom-01` |
| Development Board | ESP32-S3 DevKitC-1 |
| Framework | ESP-IDF |
| Sensor | DHT11 Temperature and Humidity Sensor |
| Sensor Data Pin | GPIO 11 |
| Test Duration | Approximately 6 minutes and 8 seconds |
| Result | PARTIAL PASS |

## 2. Hardware Configuration

The DHT11 sensor was connected to the Living Room ESP32-S3 board.

| DHT11 Pin | ESP32-S3 Connection |
|---|---|
| VCC | 3.3V |
| DATA | GPIO 4 |
| GND | GND |

## 3. Test Procedure

1. Connect the DHT11 sensor to the Living Room ESP32-S3 using the configured GPIO pin.
2. Upload the Living Room firmware using the `livingroom` PlatformIO environment.
3. Open the serial monitor at 115200 baud.
4. Verify the device reports Room ID 4 and device ID `esp32s3-livingroom-01`.
5. Observe temperature and humidity readings at the configured sampling interval.
6. Monitor the DHT11 validity status and check for timeout errors.
7. Verify that the sensor readings are included in the MQTT telemetry messages.
8. Continue monitoring for at least three minutes to observe sensor stability and recovery after any reading errors.

## 4. Test Results

### Temperature and Humidity Readings

The DHT11 produced valid temperature and humidity readings throughout most of the test.

| Measurement | Observed Results |
|---|---|
| Temperature | Mostly 22.6°C, later reaching 23.0°C |
| Humidity | Consistently 47.0% |
| Valid Readings | Repeated successful readings |
| Invalid Readings | One recorded timeout |
| Recovery | Subsequent reading returned valid values |

### DHT11 Timeout Observation

One intermittent timeout occurred during the test.

```text
W (332659) DHT11: Timeout: waiting for bit 39 LOW
E (332669) SMART_HOME: DHT11 reading failed: ESP_ERR_TIMEOUT
```

The following sensor reading recovered successfully:

```text
I (337709) SMART_HOME: Temperature: 22.6 C
I (337719) SMART_HOME: Humidity: 47.0%
```

The sensor continued producing valid readings after the timeout.

## 5. MQTT Verification

The Living Room ESP32 successfully connected to the EMQX MQTT broker using a secure connection.

**MQTT Topic:**

```text
smarthome/rooms/4/devices/esp32s3-livingroom-01/telemetry
```

A representative successful telemetry payload:

```json
{
  "room_id": 4,
  "device_id": "esp32s3-livingroom-01",
  "temperature_c": 22.6,
  "humidity_percent": 47.0,
  "dht11_valid": true,
  "motion_detected": true,
  "pir_valid": true,
  "light_raw": 300,
  "light_percent": 7.33,
  "ldr_valid": true
}
```

MQTT publishing continued successfully during the test. The recorded telemetry contained valid DHT11 readings after the timeout recovery.

## 6. Test Conclusion

The Living Room DHT11 sensor successfully measured temperature and humidity and transmitted its readings through MQTT. The sensor maintained consistent readings for most of the approximately six-minute test period.

However, one intermittent timeout occurred while reading the sensor data. The next reading recovered successfully, and MQTT telemetry continued without interruption.

**Final Result: PARTIAL PASS**

The DHT11 is operational, but its occasional reading timeout indicates that further observation or hardware inspection may be necessary to improve sensor reliability.