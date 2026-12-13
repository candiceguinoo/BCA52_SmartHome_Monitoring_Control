# Living Room LDR Hardware Test

## 1. Test Configuration

| Item | Configuration |
|---|---|
| Room | Living Room |
| Room ID | 4 |
| Device ID | `esp32s3-livingroom-01` |
| Development Board | ESP32-S3 DevKitC-1 |
| Framework | ESP-IDF |
| Sensor | Light Dependent Resistor (LDR) |
| ADC GPIO | GPIO1 |
| Resistor | 10kΩ |
| MQTT Topic | `smarthome/rooms/4/devices/esp32s3-livingroom-01/telemetry` |

## 2. Wiring Configuration

The LDR was connected to the ESP32-S3 using a voltage divider with a 10kΩ resistor.

| LDR Circuit | ESP32-S3 Connection |
|---|---|
| LDR upper terminal | 3.3V |
| LDR and resistor junction | GPIO1 |
| 10kΩ resistor lower terminal | GND |

### Voltage Divider

```text
       ESP32-S3 3.3V
             |
            LDR
             |
             +---------- GPIO1
             |
           10kΩ
             |
        ESP32-S3 GND
```

## 3. Test Procedure

Three lighting conditions were tested:

1. **Normal lighting:** The LDR was exposed to the room's normal lighting.
2. **Flashlight:** A phone flashlight was directed toward the LDR.
3. **Darkness:** The LDR was completely covered to minimize incoming light.

For each condition, the serial monitor readings were observed. The corresponding MQTT telemetry was also checked to verify that the sensor readings were published correctly.

## 4. Test Results

### 4.1 Normal Room Lighting

Observed readings:

| Measurement | Result |
|---|---:|
| Light Raw | 251–292 |
| Normalized Light Level | 6.13–7.13% |
| LDR Valid | `true` |

The LDR produced consistent readings under normal room lighting.

MQTT verification:

```json
{
  "room_id": 4,
  "device_id": "esp32s3-livingroom-01",
  "light_raw": 285,
  "light_percent": 6.96,
  "ldr_valid": true
}
```

MQTT message publishing was successful.

### 4.2 Flashlight Test

Observed readings:

| Measurement | Result |
|---|---:|
| Light Raw | 2,483–3,865 |
| Normalized Light Level | 60.63–94.38% |
| LDR Valid | `true` |

The sensor readings increased significantly when the flashlight was directed toward the LDR, demonstrating its response to increased light intensity.

MQTT verification:

```json
{
  "room_id": 4,
  "device_id": "esp32s3-livingroom-01",
  "light_raw": 3429,
  "light_percent": 83.74,
  "ldr_valid": true
}
```

MQTT message publishing was successful.

### 4.3 Darkness Test

Observed readings:

| Measurement | Result |
|---|---:|
| Light Raw | 0–38 |
| Normalized Light Level | 0.00–0.93% |
| LDR Valid | `true` |

When the LDR was covered, the readings decreased significantly, reaching zero in several samples.

MQTT verification:

```json
{
  "room_id": 4,
  "device_id": "esp32s3-livingroom-01",
  "light_raw": 0,
  "light_percent": 0.00,
  "ldr_valid": true
}
```

MQTT message publishing was successful.

## 5. MQTT Verification

The ESP32-S3 successfully published the LDR readings to:

```text
smarthome/rooms/4/devices/esp32s3-livingroom-01/telemetry
```

The MQTT payload contained the correct room ID, device ID, raw ADC value, normalized light percentage, and LDR validity status.

The MQTT readings matched the corresponding serial monitor readings in all three lighting conditions.

## 6. Test Summary

| Test Condition | Result |
|---|---|
| Normal Room Lighting | PASS |
| Flashlight | PASS |
| Darkness | PASS |
| LDR Validity | PASS |
| MQTT Telemetry | PASS |

## 7. Conclusion

The Living Room LDR sensor was successfully tested using the ESP32-S3 DevKitC-1 with GPIO1 and a 10kΩ voltage divider resistor.

The sensor responded correctly to all three lighting conditions. The raw ADC readings and normalized light percentages increased under flashlight illumination and decreased when the sensor was covered.

The LDR remained valid throughout the tests, and the ESP32-S3 successfully published the readings to the EMQX MQTT broker. The MQTT payloads matched the serial monitor readings.

**Overall Result: PASS**

The Living Room LDR hardware and MQTT telemetry were successfully verified.
