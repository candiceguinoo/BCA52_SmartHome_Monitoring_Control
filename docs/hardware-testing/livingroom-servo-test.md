
# Living Room SG90 Servo Motor Hardware Test

## 1. Test Overview

This test verifies the functionality of the SG90 servo motor connected to the Living Room ESP32-S3. The servo acts as the door lock actuator and receives commands through MQTT. It also verifies the automatic relocking feature implemented using a dedicated FreeRTOS servo control task.

| Item | Configuration |
|---|---|
| Room | Living Room |
| Room ID | 4 |
| Device ID | `esp32s3-livingroom-01` |
| Microcontroller | ESP32-S3 |
| Actuator | SG90 Servo Motor |
| Signal Pin | GPIO5 |
| PWM Frequency | 50 Hz |
| Locked Position | 0° |
| Unlocked Position | 90° |
| Automatic Relock Interval | 10 seconds |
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

When an `UNLOCK` command is received, the servo moves to 90° and starts the 10-second automatic relock timer. Once the timer expires, the dedicated servo control task automatically returns the servo to 0°.

## 4. Testing Procedure

1. Connected the SG90 servo motor to the Living Room ESP32-S3 and Arduino Uno.
2. Connected both boards to the laptop using USB cables.
3. Uploaded the Living Room firmware to the ESP32-S3.
4. Opened the serial monitor at 115200 baud to observe system logs.
5. Connected MQTTX to the MQTT broker.
6. Published the `UNLOCK` command to the servo command topic using QoS 1.
7. Observed the physical servo movement to 90°.
8. Waited approximately 10 seconds for the automatic relock feature.
9. Verified that the servo physically returned to 0°.
10. Published the `LOCK` command to verify immediate locking.
11. Checked that sensor telemetry continued publishing while the servo was operating.

## 5. Test Results

| Test Case | Expected Result | Actual Result | Status |
|---|---|---|---|
| MQTT UNLOCK Command | Servo moves to 90° | Servo physically moved to 90° | PASS |
| MQTT LOCK Command | Servo moves to 0° | Servo moved to 0° | PASS |
| MQTT Command Reception | ESP32-S3 receives servo commands | Commands processed successfully | PASS |
| Automatic Relock | Servo returns to 0° after 10 seconds | Servo automatically returned to 0° | PASS |
| Dedicated Servo Task | Servo control runs independently of the MQTT callback | `SERVO_TASK` processed the automatic relock | PASS |
| Sensor Telemetry | Sensor readings continue publishing | MQTT telemetry continued publishing during servo operation | PASS |

### Serial Monitor Evidence

**Automatic Relock:**

The following serial monitor output confirmed that the automatic relock timer expired and the servo returned to its locked position.

```text
I (79092) SERVO_TASK: Automatic door relock timeout
I (79092) SERVO: Servo moved to 0 degrees
I (79092) SERVO_TASK: Door automatically locked
```

**Sensor Monitoring and MQTT Telemetry:**

Sensor readings continued during servo operation, including temperature, humidity, motion, and light measurements.

The MQTT task also continued publishing telemetry successfully:

```text
MQTT_TASK: Publishing latest sensor reading
MQTT_MANAGER: Published sensor data.
MQTT_MANAGER: MQTT message published successfully
```

The MQTTX test also confirmed that the `UNLOCK` command was published to the correct Living Room servo command topic using QoS 1.

## 6. Conclusion

The Living Room SG90 servo motor hardware test was successfully completed. The ESP32-S3 received MQTT commands through the configured servo command topic and controlled the servo motor according to the requested door position.

The `UNLOCK` command moved the servo to 90°, while the `LOCK` command moved it back to 0°. The automatic relock feature was also successfully verified: after approximately 10 seconds, the dedicated FreeRTOS servo control task automatically returned the servo to its locked position.

Sensor acquisition and MQTT telemetry continued during servo operation without interruption.

Based on the observed hardware and software results, the Living Room servo motor integration is considered a **PASS**.
