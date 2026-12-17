<div align="center">

# 🏠 BCA52 Smart Home Logging, Monitoring, and Remote Control Using ESP32

### A Four-Room ESP32-Based Smart Home Project Built with ESP-IDF and FreeRTOS

Monitor temperature, humidity, motion, and light conditions across four rooms, store sensor readings in a time-series database, and visualize the collected data through Grafana and a PHP Database Viewer. The Living Room node also supports remote servo door-lock control.

![Board](https://img.shields.io/badge/Board-ESP32%20%7C%20ESP32--S3-red)
![Framework](https://img.shields.io/badge/Framework-ESP--IDF%206.0.1-blue)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green)
![Language](https://img.shields.io/badge/Language-C-blue)
![Build](https://img.shields.io/badge/Build-PlatformIO-orange)
![Rooms](https://img.shields.io/badge/Rooms-4-brightgreen)

</div>

---
## Project Overview

The **Smart Home Logging, Monitoring, and Remote Control System** is a four-node Internet of Things (IoT) project designed to monitor and control different areas of a model smart home.

Each ESP32 board represents one room: Kitchen, Bathroom, Bedroom, and Living Room. Every node measures temperature, humidity, motion, and light conditions using DHT11, PIR, and LDR sensors.

The firmware is written in native ESP-IDF using the C programming language and FreeRTOS. The Arduino framework and Arduino libraries are not used.

The system uses a centralized HTTP-to-MQTT gateway architecture:

- Kitchen, Bathroom, and Bedroom send authenticated HTTP telemetry to the Living Room node.
- Living Room acts as the central gateway and forwards telemetry from all four rooms to the EMQX broker through MQTT over TLS.
- Telegraf subscribes to the MQTT broker and writes the received data into InfluxDB 3 Core.
- Grafana and a PHP-based Database Viewer display current sensor readings and historical records.

The Living Room node also controls an SG90 servo motor through MQTT commands. The servo simulates a smart door lock that automatically returns to the locked position after 10 seconds.

> [!IMPORTANT]
> **Door Lock Demonstration**
>
> The SG90 servo is used to demonstrate remote actuator control. It is not a security-rated door lock.

---

## At a Glance

| Monitoring | Processing | Communication | Data and Control |
|---|---|---|---|
| 4 rooms, DHT11, PIR, LDR | ESP-IDF, FreeRTOS, queues | HTTP, MQTT over TLS | InfluxDB, Grafana, PHP Viewer, SG90 |

### Telemetry Path

1. Kitchen, Bathroom, and Bedroom send sensor readings to the Living Room through HTTP.
2. Living Room validates and queues the incoming telemetry.
3. The MQTT publishing task forwards accepted readings to EMQX.
4. Telegraf collects MQTT messages and writes them to InfluxDB.
5. Grafana and the PHP Database Viewer display the collected information.

### Door Control Path

1. MQTTX publishes `LOCK` or `UNLOCK` to the Living Room servo command topic.
2. EMQX delivers the command to the Living Room ESP32.
3. The Living Room validates the command and sends it to the servo control task.
4. The servo moves to the requested position.
5. After an `UNLOCK` command, the servo automatically returns to 0 degrees after 10 seconds.
