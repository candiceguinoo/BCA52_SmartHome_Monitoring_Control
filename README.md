# BCA52_SmartHome_Monitoring_Control
Smart Home Logging, Monitoring, and Remote Control Using ESP32. Four-node IoT system with DHT11, PIR, and LDR sensors logging to InfluxDB and Grafana, plus MQTT-controlled servo door lock. Native ESP-IDF and FreeRTOS.

Telemetry architecture: Kitchen, Bathroom, and Bedroom send HTTP telemetry to
the Living Room ESP32 gateway. The Living Room forwards all four rooms to EMQX
over MQTT/TLS and continues to control the servo. See
[the gateway setup and validation guide](docs/architecture/http-mqtt-gateway.md)
before building deployment firmware; a reserved gateway address and local
per-device tokens must be configured first.
