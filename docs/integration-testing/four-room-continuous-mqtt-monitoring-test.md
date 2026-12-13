# Four-Room Continuous MQTT Monitoring Test

## Test Objective
Verify that all four ESP32 devices continuously publish sensor telemetry to the EMQX MQTT broker while operating simultaneously.

## Test Configuration
- MQTT Client: MQTTX
- MQTT Subscription Topic: `smarthome/rooms/+/devices/+/telemetry`
- QoS: 0
- Observation Duration: Approximately 58 seconds
- Number of Devices: 4

## Expected Devices

| Room | Room ID | Device ID |
|---|---:|---|
| Kitchen | 1 | `esp32-kitchen-01` |
| Bathroom | 2 | `esp32-bathroom-01` |
| Bedroom | 3 | `esp32s3-bedroom-01` |
| Living Room | 4 | `esp32s3-livingroom-01` |

## Test Procedure
1. Power on all four ESP32 devices.
2. Connect all devices to the Wi-Fi network and MQTT broker.
3. Open MQTTX and subscribe to `smarthome/rooms/+/devices/+/telemetry`.
4. Observe incoming telemetry messages from all four rooms.
5. Check the room IDs, device IDs, and sensor validity fields.
6. Record the received messages during the observation period.

## Actual Results
- MQTTX received telemetry from all four ESP32 devices.
- Kitchen telemetry was received with Room ID 1 and device ID `esp32-kitchen-01`.
- Bathroom telemetry was received with Room ID 2 and device ID `esp32-bathroom-01`.
- Bedroom telemetry was received with Room ID 3 and device ID `esp32s3-bedroom-01`.
- Living Room telemetry was received with Room ID 4 and device ID `esp32s3-livingroom-01`.
- Messages from the devices continued appearing during the approximately 58-second recording.
- The received payloads included temperature, humidity, motion, light readings, and sensor validity fields.
- Some Kitchen and Bathroom samples showed `dht11_valid: false`, while other displayed samples showed valid DHT11 readings.
- The MQTT telemetry messages continued to be received despite intermittent DHT11 reading failures.

## Conclusion
**PASS** - All four ESP32 devices successfully transmitted sensor telemetry to the EMQX MQTT broker during the recorded observation period. MQTTX confirmed that messages from Kitchen, Bathroom, Bedroom, and Living Room were received using the wildcard subscription.

Intermittent DHT11 reading failures were observed in some samples but did not prevent the devices from publishing MQTT telemetry.
