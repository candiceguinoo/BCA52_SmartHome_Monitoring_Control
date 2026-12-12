# Bathroom ESP32 â€“ DHT11 Hardware Test Report

## 1. Test Information

| Item | Details |
|---|---|
| Project | BCA52 Smart Home Monitoring and Control |
| Test Environment | Bathroom |
| ESP32 Board | ESP32 DevKit V1 (ESP-WROOM-32) |
| Room ID | 2 |
| Device ID | `esp32-bathroom-01` |
| Test Date | December 13, 2026 |
| Serial Port | COM7 |
| Baud Rate | 115200 |

## 2. Hardware Configuration

The Bathroom ESP32 was tested using a DHT11 temperature and humidity sensor.

### DHT11 Pin Connections

| DHT11 Pin | ESP32 Connection |
|---|---|
| GND | GND |
| DATA | GPIO 4 |
| VCC | 3.3V |

## 3. Test Results

### 3.1 Temperature and Humidity Readings

**Status: PARTIAL PASS**

The DHT11 successfully returned temperature and humidity readings during most sampling cycles. However, two intermittent communication timeouts were observed during the test.

Observed readings from the serial monitor:

| Temperature (deg C) | Humidity (%) | Result |
|---:|---:|---|
| 28.4 | 77.0 | Success |
| 28.3 | 77.0 | Success |
| 28.3 | 77.0 | Success |
| â€” | â€” | Timeout |
| 28.4 | 77.0 | Success |
| 28.4 | 77.0 | Success |
| 28.3 | 77.0 | Success |
| 28.4 | 77.0 | Success |
| â€” | â€” | Timeout |
| 28.4 | 77.0 | Success |
| 28.5 | 77.0 | Success |
| 28.5 | 76.0 | Success |
| 28.4 | 76.0 | Success |

**Observed measurement ranges:**
- Temperature: 28.3Â°Câ€“28.5Â°C
- Humidity: 76%â€“77%

**Observed errors:**

First timeout:
`Timeout: waiting for bit 18 HIGH`

Second timeout:
`Timeout: waiting for bit 22 LOW`

Both failures returned `ESP_ERR_TIMEOUT`. The sensor subsequently recovered and produced valid readings.

### 3.2 Serial Monitor Evidence

Examples of successful readings:

```text
I (5918) SMART_HOME: Temperature: 28.4 C
I (5928) SMART_HOME: Humidity: 77.0%

I (10978) SMART_HOME: Temperature: 28.3 C
I (10988) SMART_HOME: Humidity: 77.0%

I (133278) SMART_HOME: Temperature: 28.5 C
I (133288) SMART_HOME: Humidity: 77.0%
```

Examples of failed readings:

```text
W (21078) DHT11: Timeout: waiting for bit 18 HIGH
E (21088) SMART_HOME: DHT11 reading failed: ESP_ERR_TIMEOUT

W (87428) DHT11: Timeout: waiting for bit 22 LOW
E (87438) SMART_HOME: DHT11 reading failed: ESP_ERR_TIMEOUT
```

Successful readings after the timeout errors confirmed that the sensor recovered without restarting the ESP32.

## 4. Issues Identified

1. The DHT11 occasionally returns `ESP_ERR_TIMEOUT`.
2. Temperature and humidity readings remain within a narrow range during successful sampling cycles.
3. The sensor successfully recovers after communication failures.
4. Further investigation of the DHT11 communication timing is needed to improve reliability.

## 5. Next Actions

- Investigate the intermittent DHT11 timeout errors.
- Review the DHT11 communication timing in the driver.
- Repeat the hardware test after any driver modifications.
- Compare the Bathroom results with the Kitchen DHT11 test.

## 6. Conclusion

The Bathroom ESP32 DHT11 hardware test successfully demonstrated temperature and humidity data acquisition using GPIO 4.

The sensor produced temperature readings between 28.3Â°C and 28.5Â°C and humidity readings between 76% and 77%. However, two intermittent communication timeouts were observed during the monitoring session.

The sensor recovered after both errors and continued producing valid readings. Therefore, the Bathroom DHT11 is considered partially functional, with further troubleshooting required before it can be declared fully reliable.

## 7. MQTT Telemetry Verification

**Result: PASS â€“ ESP32 to EMQX to MQTTX**

The Bathroom ESP32 successfully transmitted sensor readings to the EMQX MQTT broker. The MQTT Manager generated JSON telemetry containing the Room 2 and Bathroom device information.

### Test Configuration

- Environment: Bathroom
- Room ID: 2
- Device ID: `esp32-bathroom-01`
- MQTT Topic: `smarthome/rooms/2/devices/esp32-bathroom-01/telemetry`
- QoS: 0

### Verified Sensor Readings

An example successful MQTT message was received during the test:

| Parameter | Verified Value |
|---|---:|
| Temperature | 28.4Â°C |
| Humidity | 77.0% |
| DHT11 Valid | true |
| Motion | DETECTED |
| PIR Valid | true |
| Light Raw | 2279 |
| Light Level | 55.65% |
| LDR Valid | true |
| Timestamp | 61341478 |

### MQTTX Received Payload

Topic: `smarthome/rooms/2/devices/esp32-bathroom-01/telemetry`

QoS: 0

```json
{
  "room_id": 2,
  "device_id": "esp32-bathroom-01",
  "timestamp_us": 61341478,
  "temperature_c": 28.4,
  "humidity_percent": 77.0,
  "dht11_valid": true,
  "motion_detected": true,
  "pir_valid": true,
  "light_raw": 2279,
  "light_percent": 55.65,
  "ldr_valid": true
}
```

### Failed Reading Verification

During a DHT11 timeout, the MQTT Manager correctly reported:

```json
{
  "room_id": 2,
  "device_id": "esp32-bathroom-01",
  "temperature_c": 0.0,
  "humidity_percent": 0.0,
  "dht11_valid": false
}
```

The following successful MQTT publications reported `dht11_valid: true` with actual sensor readings.

### Conclusion

The test verified successful telemetry transmission from the Bathroom ESP32 to the EMQX broker and MQTTX client. The system also correctly represented failed DHT11 readings through the `dht11_valid` field.

MQTT telemetry is considered PASS, while DHT11 hardware reliability remains PARTIAL PASS.

