# Bedroom LDR Hardware Test

## 1. Test Information

| Item | Details |
|---|---|
| Project | BCA52 Smart Home Monitoring and Control |
| Room | Bedroom |
| Room ID | 3 |
| Device ID | `esp32s3-bedroom-01` |
| Board | ESP32-S3 DevKitC-1 |
| Sensor | Light Dependent Resistor (LDR) |
| ADC GPIO | GPIO 1 |
| Resistor | 10kΩ |
| Test Status | PASS |

## 2. Hardware Configuration

The Bedroom LDR is connected to GPIO 1 of the ESP32-S3 using a voltage divider with a 10kΩ resistor.

### Wiring

| Component | Connection |
|---|---|
| 3.3V | One terminal of the LDR |
| LDR other terminal | GPIO 1 and one terminal of the 10kΩ resistor |
| 10kΩ resistor other terminal | GND |

### Voltage Divider Configuration

```text
       ESP32-S3 3.3V
             |
            LDR
             |
             +---------- GPIO 1
             |
           10kΩ
             |
        ESP32-S3 GND
```

## 3. Test Procedure

1. Connect the LDR circuit to GPIO 1 of the ESP32-S3.
2. Upload the Bedroom firmware.
3. Open the serial monitor at 115200 baud.
4. Observe the sensor readings under normal room lighting.
5. Direct a flashlight toward the LDR and observe the changes.
6. Cover the LDR completely to simulate darkness.
7. Check the raw ADC and normalized light percentage.
8. Verify that `ldr_valid` remains true.
9. Verify the corresponding sensor readings through MQTTX.

## 4. Test Results

### 4.1 Normal Room Lighting

| Reading | Observed Value |
|---|---:|
| Light Raw | 57–61 |
| Light Level (normalized) | 1.39–1.49% |
| LDR Valid | true |

The LDR produced low and relatively stable readings under normal room lighting.

### 4.2 Flashlight

| Reading | Observed Value |
|---|---:|
| Light Raw | 829–3973 |
| Light Level (normalized) | 20.24–97.02% |
| LDR Valid | true |

When a flashlight was directed toward the LDR, the ADC readings increased significantly. This confirms that the sensor responds to increased light intensity.

### 4.3 Fully Covered (Darkness)

| Reading | Observed Value |
|---|---:|
| Light Raw | 0–63 |
| Light Level (normalized) | 0.00–1.54% |
| LDR Valid | true |

When the LDR was completely covered, the readings decreased to zero or near zero, indicating a dark environment.

### 4.4 Summary of Results

| Test Condition | Expected Result | Actual Result | Status |
|---|---|---|---|
| Normal room lighting | Low and stable readings | 57–61 ADC | PASS |
| Flashlight | Increased ADC readings | 829–3973 ADC | PASS |
| Darkness | Very low ADC readings | 0–63 ADC | PASS |
| Sensor validity | Valid sensor readings | `ldr_valid: true` | PASS |
| Light level response | Changes according to light intensity | Confirmed | PASS |

## 5. MQTT Verification

The Bedroom ESP32 successfully published LDR readings to the MQTT broker.

**MQTT Topic:**

`smarthome/rooms/3/devices/esp32s3-bedroom-01/telemetry`

**Normal room lighting payload:**

```json
{
  "room_id": 3,
  "device_id": "esp32s3-bedroom-01",
  "timestamp_us": 499901889,
  "temperature_c": 27.5,
  "humidity_percent": 80.6,
  "dht11_valid": true,
  "motion_detected": false,
  "pir_valid": true,
  "light_raw": 60,
  "light_percent": 1.47,
  "ldr_valid": true
}
```

**Flashlight payload:**

```json
{
  "room_id": 3,
  "device_id": "esp32s3-bedroom-01",
  "timestamp_us": 550901891,
  "temperature_c": 27.5,
  "humidity_percent": 80.4,
  "dht11_valid": true,
  "motion_detected": false,
  "pir_valid": true,
  "light_raw": 2984,
  "light_percent": 72.87,
  "ldr_valid": true
}
```

**Darkness payload:**

```json
{
  "room_id": 3,
  "device_id": "esp32s3-bedroom-01",
  "timestamp_us": 20511891,
  "temperature_c": 27.4,
  "humidity_percent": 80.4,
  "dht11_valid": true,
  "motion_detected": false,
  "pir_valid": true,
  "light_raw": 0,
  "light_percent": 0.00,
  "ldr_valid": true
}
```

The MQTT telemetry values matched the sensor readings displayed in the serial monitor. MQTT publishing was successful under all verified test conditions.

## 6. Conclusion

The Bedroom LDR hardware test was successful. The sensor responded correctly to normal room lighting, increased light from a flashlight, and darkness. The ADC readings changed according to the light conditions, and `ldr_valid` remained true throughout the test.

MQTT telemetry was also successfully published and verified through MQTTX.

**Overall Hardware Test Result: PASS**