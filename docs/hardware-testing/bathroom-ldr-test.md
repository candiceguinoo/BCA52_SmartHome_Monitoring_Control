# Bathroom LDR Hardware Test

## 1. Test Information

| Item | Configuration |
|---|---|
| Room | Bathroom |
| Room ID | 2 |
| Device ID | `esp32-bathroom-01` |
| Board | ESP32 DevKit V1 |
| Framework | ESP-IDF 6.0.1 |
| Sensor | Light Dependent Resistor (LDR) |
| ADC Pin | GPIO 34 |
| Voltage Divider Resistor | 10kΩ |
| MQTT Broker | EMQX Cloud (TLS) |
| MQTT Topic | `smarthome/rooms/2/devices/esp32-bathroom-01/telemetry` |

## 2. Hardware Configuration and Wiring

The LDR was connected to the Bathroom ESP32 using a voltage-divider circuit with a 10kΩ fixed resistor.

### Wiring Connections

| Component | ESP32 Connection |
|---|---|
| LDR terminal 1 | 3.3V |
| LDR terminal 2 | GPIO 34 (ADC junction) |
| 10kΩ resistor terminal 1 | GPIO 34 (ADC junction) |
| 10kΩ resistor terminal 2 | GND |

### Circuit Layout

```text
       ESP32 3.3V
           |
          LDR
           |
           +---------- GPIO34
           |
          10kΩ
           |
       ESP32 GND
```

## 3. Testing Procedure

The LDR was tested under three different lighting conditions to verify its response to changes in light intensity.

1. Normal Room Lighting – The LDR was exposed to the normal lighting conditions of the bathroom.
2. Bright Light – A phone flashlight was directed toward the LDR.
3. Darkness – The LDR was completely covered to block incoming light.

The ESP32 continuously collected ADC readings and converted them into normalized light percentages. Sensor readings and validity status were also monitored through the serial output and MQTT telemetry.

## 4. Test Results

### A. Normal Room Lighting

| Measurement | Observed Value |
|---|---|
| ADC Raw Range | 2256–2271 |
| Normalized Light Level | 55.09–55.46% |
| LDR Validity | `true` |
| Result | PASS |

The sensor produced stable readings under normal bathroom lighting, with ADC values ranging from 2256 to 2271.

### B. Bright Light

| Measurement | Observed Value |
|---|---|
| ADC Raw Range | 3387–4095 |
| Normalized Light Level | 82.71–100.00% |
| LDR Validity | `true` |
| Result | PASS |

When a phone flashlight was directed toward the LDR, the ADC readings increased significantly. The sensor reached the maximum 12-bit ADC reading of 4095, equivalent to 100.00%.

### C. Darkness

| Measurement | Observed Value |
|---|---|
| ADC Raw Range | 190–562 |
| Normalized Light Level | 4.64–13.72% |
| LDR Validity | `true` |
| Result | PASS |

When the LDR was completely covered, the ADC readings decreased significantly, confirming that the sensor responds to reduced light exposure.

### Summary of Measurements

| Lighting Condition | ADC Raw Range | Normalized Light Level |
|---|---:|---:|
| Normal Room Lighting | 2256–2271 | 55.09–55.46% |
| Bright Light | 3387–4095 | 82.71–100.00% |
| Darkness | 190–562 | 4.64–13.72% |

## 5. MQTT Verification

The LDR readings were successfully transmitted to the EMQX Cloud MQTT broker through a secure TLS connection.

**MQTT Configuration:**

| Item | Value |
|---|---|
| Broker | EMQX Cloud |
| Connection | MQTT over TLS |
| Room ID | 2 |
| Device ID | `esp32-bathroom-01` |
| Topic | `smarthome/rooms/2/devices/esp32-bathroom-01/telemetry` |

### Sample MQTT Payload – Normal Room Lighting

```json
{
  "room_id": 2,
  "device_id": "esp32-bathroom-01",
  "light_raw": 2262,
  "light_percent": 55.24,
  "ldr_valid": true
}
```

### Sample MQTT Payload – Bright Light

```json
{
  "room_id": 2,
  "device_id": "esp32-bathroom-01",
  "light_raw": 4095,
  "light_percent": 100.00,
  "ldr_valid": true
}
```

### Sample MQTT Payload – Darkness

```json
{
  "room_id": 2,
  "device_id": "esp32-bathroom-01",
  "light_raw": 562,
  "light_percent": 13.72,
  "ldr_valid": true
}
```

The MQTT logs confirmed successful publication of sensor readings to the Bathroom telemetry topic. The `ldr_valid` field remained `true` during the tested lighting conditions.

## 6. Conclusion

The Bathroom LDR hardware test successfully verified the sensor's ability to detect changes in light intensity under normal room lighting, bright light, and darkness.

The ADC readings increased under bright light and decreased when the sensor was covered. The sensor also maintained valid readings, and the collected data was successfully transmitted to the EMQX Cloud MQTT broker.

**Overall Result: PASS**

The Bathroom LDR and its voltage-divider circuit are functioning correctly.