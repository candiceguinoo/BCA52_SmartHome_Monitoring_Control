# Kitchen ESP32 – DHT11 Hardware Test Report

## 1. Test Information

| Item | Details |
|---|---|
| Project | BCA52 Smart Home Monitoring and Control |
| Test Environment | Kitchen |
| ESP32 Board | ESP32 DevKit V1 (ESP-WROOM-32) |
| Room ID | 1 |
| Device ID | `esp32-kitchen-01` |
| Test Date | December 12, 2026 |
| Serial Port | COM7 |
| Baud Rate | 115200 |

## 2. Hardware Configuration

The Kitchen ESP32 was tested using DHT11 Sensor #4, which has clearly labeled pins.

### DHT11 Pin Connections

| DHT11 Pin | ESP32 Connection |
|---|---|
| GND | GND |
| DATA | GPIO 4 |
| VCC | 3.3V |

## 3. Test Results

### 3.1 Temperature and Humidity Readings

**Status: PARTIAL PASS**

The DHT11 successfully returned temperature and humidity readings. However, intermittent communication timeouts were also observed.

Observed readings from the serial monitor:

| Temperature (°C) | Humidity (%) | Result |
|---:|---:|---|
| 27.3 | 87.6 | Success |
| 27.7 | 93.4 | Success |
| — | — | Timeout |
| 27.7 | 86.4 | Success |
| — | — | Timeout |
| 27.6 | 86.4 | Success |
| 27.6 | 86.4 | Success |
| 27.5 | 86.6 | Success |
| 27.5 | 86.6 | Success |
| — | — | Timeout |
| 27.5 | 86.8 | Success |
| 27.4 | 86.9 | Success |

**Observed measurement ranges:**
- Temperature: 27.3°C–27.7°C
- Humidity: 86.4%–93.4%

**Observed error:**

`DHT11 reading failed: ESP_ERR_TIMEOUT`

The longer serial-monitor excerpt contained 8 successful readings and 2 timeout errors across 10 consecutive sampling cycles. An earlier excerpt also showed successful readings and an additional timeout.

### 3.2 Serial Monitor Evidence

Examples of successful readings:

```text
I (26158) SMART_HOME: Temperature: 27.3 C
I (26168) SMART_HOME: Humidity: 87.6%

I (31208) SMART_HOME: Temperature: 27.7 C
I (31218) SMART_HOME: Humidity: 93.4%
```

Example of a failed reading:

```text
E (36268) SMART_HOME: DHT11 reading failed: ESP_ERR_TIMEOUT
```

Additional successful readings:

```text
I (81748) SMART_HOME: Temperature: 27.6 C
I (81758) SMART_HOME: Humidity: 86.4%

I (91858) SMART_HOME: Temperature: 27.6 C
I (91868) SMART_HOME: Humidity: 86.4%

I (117138) SMART_HOME: Temperature: 27.4 C
I (117148) SMART_HOME: Humidity: 86.9%
```

## 4. Issues Identified

1. The DHT11 occasionally returns `ESP_ERR_TIMEOUT`.
2. Temperature and humidity readings are successfully obtained during most sampling cycles in the longer test excerpt.
3. Communication reliability still needs improvement.

## 5. Next Actions

- Investigate the intermittent DHT11 timeout errors.
- Review the DHT11 communication timing in the driver.
- Repeat the hardware test after any driver modifications.
- Record the updated results and compare the sensor's reliability.

## 6. Conclusion

The initial Kitchen ESP32 DHT11 hardware test successfully demonstrated temperature and humidity data acquisition using GPIO 4.

The sensor produced temperature readings between 27.3°C and 27.7°C and humidity readings between 86.4% and 93.4%. However, intermittent communication timeouts were observed.

The DHT11 is therefore considered partially functional, with further troubleshooting required before it can be declared fully operational.