# BCA52 Smart Home Monitoring and Control

**Smart Home Logging, Monitoring, and Remote Control Using ESP32, FreeRTOS, HTTP, MQTT, InfluxDB, and Grafana**

## Project Overview

This BCA52 laboratory project monitors **four rooms**—Kitchen, Bathroom, Bedroom, and Living Room—using separate ESP32-family boards. Every room measures temperature, humidity, ambient light, and motion. The Living Room additionally controls an SG90 servo used as a demonstration door lock.

Kitchen, Bathroom, and Bedroom send sensor readings through **authenticated HTTP on the local network** to the Living Room ESP32-S3 gateway. The gateway combines those readings with its own room readings and forwards them over **MQTT/TLS to EMQX**. A computer running **Telegraf, InfluxDB 3 Core, Grafana, and a PHP database viewer** collects, stores, and presents the telemetry.

**Deployment Scope:** The database, Grafana interface, and PHP viewer run **locally on the demonstration laptop (localhost), not on a hosted cloud dashboard**. This is distinct from **EMQX**, which is used as the cloud MQTT broker. The laptop, local services, Wi-Fi/hotspot, and relevant network connectivity must remain available during the demonstration.

---

## Features

- Independent telemetry from four room-specific ESP32/ESP32-S3 nodes.
- DHT11 temperature and humidity measurements, LDR light readings, and PIR motion detection.
- DHT11/LDR sampling every **2 seconds**, with PIR polling every **100 ms** and prompt updates on PIR changes.
- Local, token-authenticated HTTP forwarding from three rooms to the Living Room gateway.
- MQTT/TLS publishing through EMQX using per-room and per-device topics.
- Local time-series storage in InfluxDB 3 Core via Telegraf.
- Grafana monitoring and a PHP database viewer with room-based records and status indicators.
- Living Room MQTT-controlled SG90 servo: **LOCK**, **UNLOCK**, and **automatic relock after 10 seconds**.
- Bounded FreeRTOS queues, retry/backoff behavior, freshness checks, and runtime readiness logs.
- Separate PlatformIO build environments and documented native unit tests, static analysis, hardware checks, and integration checks.

---

## Learning Objectives

1. Build a multi-node IoT monitoring system using ESP32 and ESP32-S3 controllers.
2. Schedule sensor, networking, publishing, and actuator operations using FreeRTOS tasks.
3. Exchange data safely using FreeRTOS queues rather than directly sharing mutable sensor data between tasks.
4. Integrate local HTTP telemetry, MQTT/TLS messaging, and time-series visualization.
5. Verify firmware through builds, native unit tests, static analysis, and hardware/integration tests.
6. Recognize reliability, security, and locality limitations in a real IoT deployment.
