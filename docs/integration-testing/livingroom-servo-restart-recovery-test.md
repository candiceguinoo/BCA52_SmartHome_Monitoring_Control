# Living Room Servo Restart Recovery Test

## Test Objective
Verify that the Living Room ESP32-S3 restores MQTT servo control after a power restart and can physically operate the SG90 servo using LOCK and UNLOCK commands.

## Test Configuration
- Room ID: 4
- Device ID: esp32s3-livingroom-01
- Board: ESP32-S3
- Servo: SG90
- Servo Signal GPIO: GPIO5
- MQTT Command Topic: `smarthome/rooms/4/devices/esp32s3-livingroom-01/servo/set`
- MQTT QoS: 1

## Test Procedure
1. Restart the Living Room ESP32-S3 by disconnecting and reconnecting its USB power.
2. Wait for Wi-Fi and MQTT reconnection.
3. Confirm that the ESP32-S3 subscribes to the servo command topic again.
4. Publish `UNLOCK` through MQTTX.
5. Verify the serial output and physical servo movement.
6. Publish `LOCK` through MQTTX.
7. Verify the serial output and physical servo movement.

## Actual Results

### UNLOCK Command
- MQTTX successfully published the `UNLOCK` command.
- The ESP32-S3 received the command.
- Serial output confirmed the servo moved to 90 degrees.
- The physical servo rotated to the unlock position.

### LOCK Command
- MQTTX successfully published the `LOCK` command.
- The ESP32-S3 received the command.
- Serial output confirmed the servo moved to 0 degrees.
- The physical servo returned to the lock position.

### Additional Observation
An intermittent DHT11 timeout occurred during the test. However, the device continued operating, and the PIR and LDR readings remained valid. This did not affect servo control.

## Conclusion
**PASS** - The Living Room ESP32-S3 successfully restored MQTT servo control after a power restart. Both LOCK and UNLOCK commands were received and executed, and the physical SG90 servo moved to the expected positions.
