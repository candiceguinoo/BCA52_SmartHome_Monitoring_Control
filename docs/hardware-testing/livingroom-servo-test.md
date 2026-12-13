# Living Room SG90 Servo Motor Hardware Test

## 1. Test Overview

This test verifies the functionality of the SG90 servo motor connected to the Living Room ESP32-S3. The servo acts as the door lock actuator and receives commands through MQTT.

| Item | Configuration |
|---|---|
| Room | Living Room |
| Room ID | 4 |
| Device ID | `esp32s3-livingroom-01` |
| Microcontroller | ESP32-S3 |
| Actuator | SG90 Servo Motor |
| Signal Pin | GPIO5 |
| PWM Frequency | 50 Hz |
| MQTT Broker | EMQX Cloud |

## 2. Hardware Connections

The SG90 servo motor was connected to the ESP32-S3 and Arduino Uno as follows:

| SG90 Wire | Connection |
|---|---|
| Orange/Yellow (Signal) | ESP32-S3 GPIO5 |
| Red (VCC) | Arduino Uno 5V |
| Brown/Black (GND) | Arduino Uno GND |
| Arduino Uno GND | ESP32-S3 GND |

Both the ESP32-S3 and Arduino Uno were connected to the laptop through USB cables.

The Arduino Uno served as the temporary 5V power source for the servo motor. The ESP32-S3 handled the servo control and MQTT communication.

**Power Consideration:** The Arduino Uno's USB-powered 5V rail may not provide sufficient current for sustained servo operation. A separate regulated 5V power supply rated at least 1A is recommended for reliable operation.

## 3. MQTT Configuration

The servo receives commands through the following MQTT topic:

`smarthome/rooms/4/devices/esp32s3-livingroom-01/servo/set`

| Setting | Value |
|---|---|
| Topic | `smarthome/rooms/4/devices/esp32s3-livingroom-01/servo/set` |
| QoS | 1 |
| Payload Format | Plain Text |

The supported MQTT commands are:

| Command | Expected Servo Position |
|---|---|
| `LOCK` | 0° |
| `UNLOCK` | 90° |

## 4. Testing Procedure

1. Connected the SG90 servo motor to the Living Room ESP32-S3 and Arduino Uno.
2. Connected both boards to the laptop using USB cables.
3. Uploaded the Living Room firmware to the ESP32-S3.
4. Opened the serial monitor to observe system logs.
5. Connected MQTTX to the MQTT broker.
6. Subscribed to the servo command topic.
7. Published the `UNLOCK` command.
8. Observed the servo movement and checked the serial monitor.
9. Published the `LOCK` command.
10. Verified that the servo returned to its lock position.
11. Checked that sensor telemetry continued publishing while the servo was operating.

## 5. Test Results

| Test Case | Expected Result | Actual Result | Status |
|---|---|---|---|
| MQTT UNLOCK Command | Servo moves to 90° | Servo moved to 90° | PASS |
| MQTT LOCK Command | Servo moves to 0° | Servo moved to 0° | PASS |
| MQTT Command Reception | ESP32-S3 receives servo commands | Both commands received successfully | PASS |
| Sensor Telemetry | Sensor readings continue publishing | MQTT telemetry continued publishing during servo operation | PASS |

### Serial Monitor Evidence

**UNLOCK Command:**

```text
Received servo command: UNLOCK
Servo moved to 90 degrees
Door unlock position selected
```

**LOCK Command:**

```text
Received servo command: LOCK
Servo moved to 0 degrees
Door lock position selected
```

The serial monitor also confirmed successful MQTT telemetry publishing during the servo test.

## 6. Conclusion

The Living Room SG90 servo motor hardware test was successfully completed. The ESP32-S3 received MQTT commands through the configured servo command topic and controlled the servo motor according to the requested door position.

The `UNLOCK` command moved the servo to 90°, while the `LOCK` command moved it back to 0°. Sensor telemetry also continued publishing successfully during servo operation.

Based on the observed results, the Living Room servo motor integration is considered a **PASS**.