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
| Test Status | PENDING |

## 2. Hardware Configuration

The LDR uses an analog voltage divider connected to GPIO 1 of the ESP32-S3.

### Wiring

| Component | Connection |
|---|---|
| LDR | 3.3V to GPIO 1 junction |
| 10kΩ resistor | GPIO 1 junction to GND |
| ADC input | GPIO 1 |

### Voltage Divider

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

The following tests will be performed once the Bedroom hardware is available:

1. Connect the LDR and 10kΩ resistor according to the wiring configuration.
2. Upload the Bedroom firmware.
3. Open the serial monitor at 115200 baud.
4. Observe the ADC readings under normal room lighting.
5. Shine a flashlight on the LDR and record the readings.
6. Cover the LDR to simulate darkness and record the readings.
7. Verify the corresponding light readings in MQTT telemetry.

## 4. Test Results

| Lighting Condition | Expected Behavior | Actual Result | Status |
|---|---|---|---|
| Normal room lighting | ADC reading reflects ambient light | Not yet tested | PENDING |
| Bright light | ADC reading changes in response to increased light | Not yet tested | PENDING |
| Darkness | ADC reading changes in response to reduced light | Not yet tested | PENDING |
| Sensor validity | `ldr_valid` is true | Not yet tested | PENDING |
| MQTT telemetry | Light readings published successfully | Not yet tested | PENDING |

## 5. MQTT Verification

Expected MQTT topic:

`smarthome/rooms/3/devices/esp32s3-bedroom-01/telemetry`

The `light_raw`, `light_percent`, and `ldr_valid` fields will be checked after physical testing.

## 6. Conclusion

The Bedroom LDR is configured to use GPIO 1 on the ESP32-S3 DevKitC-1. The firmware successfully compiles for the Bedroom environment.

Physical LDR operation and MQTT telemetry verification remain pending until the Bedroom hardware is available.

**Overall Hardware Test Result: PENDING**