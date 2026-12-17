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

---
## Features

- Four-room environmental monitoring.
- Temperature and humidity monitoring using DHT11 sensors.
- Motion detection using PIR sensors.
- Light-level monitoring using LDR sensors.
- Independent FreeRTOS sensor acquisition tasks.
- Near-real-time PIR state updates using a 100 ms polling interval.
- Periodic sensor readings every 2 seconds.
- HTTP communication between the three client nodes and the Living Room gateway.
- Centralized MQTT communication through the Living Room ESP32.
- Secure MQTT communication using TLS.
- JSON telemetry validation and device authentication.
- Bounded queues and retry mechanisms for temporary communication failures.
- InfluxDB storage for sensor telemetry.
- Grafana dashboard for data visualization.
- PHP-based Database Viewer for current sensor readings and historical records.
- MQTT-controlled SG90 servo door lock.
- Automatic door relocking after 10 seconds.
- Unit testing and static code analysis using PlatformIO.

---
## Learning Objectives

This project aims to demonstrate the following learning objectives:

1. Understand the implementation of IoT systems using ESP32 microcontrollers.
2. Apply sensor interfacing and GPIO configuration.
3. Understand multitasking and task scheduling using FreeRTOS.
4. Implement inter-task communication using FreeRTOS queues.
5. Apply HTTP and MQTT communication in an IoT environment.
6. Understand centralized gateway architecture.
7. Process and transmit sensor data using JSON.
8. Store and visualize IoT telemetry using InfluxDB and Grafana.
9. Implement remote actuator control using MQTT.
10. Apply unit testing, static analysis, and functional verification.
11. Understand the limitations of local network-based IoT deployments.

---
# System Architecture

The system consists of four ESP32-based nodes, each assigned to a specific room.

| Room | Room ID | Device ID | Board | Main Role |
|---|---:|---|---|---|
| Kitchen | 1 | `esp32-kitchen-01` | ESP32 DevKit V1 | HTTP client |
| Bathroom | 2 | `esp32-bathroom-01` | ESP32 DevKit V1 | HTTP client |
| Bedroom | 3 | `esp32s3-bedroom-01` | ESP32-S3 DevKitC-1 | HTTP client |
| Living Room | 4 | `esp32s3-livingroom-01` | ESP32-S3 DevKitC-1 | HTTP-to-MQTT gateway and servo controller |

### System Architecture Diagram

```mermaid
flowchart LR
    subgraph Nodes["Four-Room Smart Home"]
        K["Kitchen ESP32<br/>DHT11 + PIR + LDR"]
        B["Bathroom ESP32<br/>DHT11 + PIR + LDR"]
        D["Bedroom ESP32-S3<br/>DHT11 + PIR + LDR"]
        L["Living Room ESP32-S3<br/>DHT11 + PIR + LDR + Servo<br/>HTTP-to-MQTT Gateway"]
    end

    K -->|"HTTP POST"| L
    B -->|"HTTP POST"| L
    D -->|"HTTP POST"| L

    L -->|"MQTT over TLS"| E["EMQX Cloud"]
    E -->|"MQTT Subscription"| T["Telegraf"]
    T --> I["InfluxDB 3 Core"]

    I --> G["Grafana Dashboard"]
    I --> P["PHP Database Viewer"]

    C["MQTTX Client"] -->|"LOCK / UNLOCK"| E
    E -->|"Servo Command"| L
