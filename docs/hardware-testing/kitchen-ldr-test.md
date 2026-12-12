# Kitchen LDR Hardware Test

## Test Configuration

| Component | Configuration |
|---|---|
| Sensor | Light Dependent Resistor (LDR) |
| Microcontroller | ESP32 DevKit V1 |
| ADC Pin | GPIO34 |
| Resistor | 10kΩ |
| Supply Voltage | 3.3V |
| Sensor Reading Interval | 5 seconds |

## Wiring Configuration

The LDR was connected to the ESP32 using a voltage divider circuit with a 10kΩ resistor.

- One LDR terminal was connected to 3.3V.
- The other LDR terminal was connected to GPIO34.
- A 10kΩ resistor was connected between GPIO34 and GND.

## Testing Procedure

The LDR was tested under three different lighting conditions to verify whether its ADC readings changed according to the amount of light received.

1. **Normal Room Lighting:** The sensor was exposed to the normal lighting conditions of the room.
2. **Flashlight Test:** A flashlight was directed toward the LDR to increase the light intensity.
3. **Darkness Test:** The LDR was covered with a finger or an opaque object to reduce the amount of light reaching the sensor.

## Test Results

| Lighting Condition | Raw ADC Reading | Normalized Light Level |
|---|---:|---:|
| Normal room lighting | 55–80 | 1.34–1.95% |
| Flashlight | 1,273–4,095 | 31.09–100.00% |
| Covered / Dark | 0–34 | 0.00–0.83% |

## MQTT Verification

The LDR readings were also verified through MQTT telemetry. The ESP32 successfully published the raw ADC value and normalized light percentage to the following topic:

`smarthome/rooms/1/devices/esp32-kitchen-01/telemetry`

The MQTT payload included the following fields:

- `light_raw` – Raw ADC reading from the LDR.
- `light_percent` – Normalized light level.
- `ldr_valid` – Indicates whether the sensor reading was valid.

The MQTT values matched the readings displayed in the ESP32 serial monitor. The `ldr_valid` field was consistently `true` during the recorded tests.

## Conclusion

The LDR successfully detected changes in light intensity under normal room lighting, flashlight exposure, and dark conditions. The ADC readings increased when more light reached the sensor and decreased when the sensor was covered. The ESP32 also successfully transmitted the sensor readings through MQTT.

**Test Result: PASS**

The LDR hardware, voltage divider circuit, ADC readings, and MQTT telemetry were verified successfully.