# Living Room Restart Recovery Test

## Test Objective
Verify that the Living Room ESP32-S3 automatically restores its Wi-Fi and MQTT connections and resumes sensor telemetry after a power restart.

## Test Configuration
- Room ID: 4
- Device ID: esp32s3-livingroom-01
- Board: ESP32-S3
- Serial Port: COM4
- Baud Rate: 115200
- Telemetry Topic: `smarthome/rooms/4/devices/esp32s3-livingroom-01/telemetry`
- Servo Topic: `smarthome/rooms/4/devices/esp32s3-livingroom-01/servo/set`

## Test Procedure
1. Confirm that Living Room telemetry is being received in MQTTX.
2. Disconnect the Living Room ESP32-S3 USB cable to simulate a power interruption.
3. Reconnect the USB cable.
4. Open the serial monitor on COM4 at 115200 baud.
5. Observe the device boot process, Wi-Fi/MQTT reconnection, and sensor telemetry.
6. Verify that Living Room telemetry appears again in MQTTX.

## Actual Results
- The serial monitor reconnected to COM4 after the USB reconnection.
- Sensor readings resumed, including temperature, humidity, motion, and light level.
- The device initially skipped MQTT publishing while the network was unavailable.
- The device successfully reconnected securely to the EMQX broker.
- The servo command topic subscription was restored.
- MQTT status changed to CONNECTED.
- Sensor telemetry was successfully published to the Living Room telemetry topic.
- MQTTX confirmed that Living Room messages were received again.

## Conclusion
**PASS** – The Living Room ESP32-S3 successfully recovered after a power restart. It restored its MQTT connection, re-established its servo topic subscription, and resumed sensor telemetry publishing.

This test verifies recovery after a power interruption. It does not verify automatic reconnection after a Wi-Fi outage.