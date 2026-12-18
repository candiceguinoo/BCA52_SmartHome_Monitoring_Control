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
```

### **Architecture Layers**

| Layer | Component | Description |
|---|---|---|
| Sensing | Four ESP32 nodes | Collects temperature, humidity, motion, and light readings. |
| Local Communication | HTTP | Three client nodes send telemetry to the Living Room gateway. |
| Gateway | Living Room ESP32 | Validates and forwards telemetry through MQTT. |
| Messaging | EMQX Cloud | Receives telemetry and distributes subscribed messages. |
| Collection | Telegraf 1.40.4 | Subscribes to MQTT telemetry topics. |
| Storage | InfluxDB 3 Core | Stores sensor telemetry in the `smarthome` database. |
| Monitoring | Grafana | Displays sensor readings and historical data. |
| Database Viewer | PHP | Displays current sensor information and historical records. |
| Actuation | SG90 Servo | Simulates a remotely controlled smart door lock. |

---

### **MQTT Topics**

The system uses MQTT topics to organize room telemetry and remote servo commands.

| Purpose | Topic |
|---|---|
| Room Telemetry | `smarthome/rooms/{room_id}/devices/{device_id}/telemetry` |
| Servo Command | `smarthome/rooms/4/devices/esp32s3-livingroom-01/servo/set` |

---

### **Telemetry Fields**

The telemetry JSON contains the following fields:

| Field | Description |
|---|---|
| `room_id` | Identifies the room. |
| `device_id` | Identifies the ESP32 device. |
| `timestamp_us` | Device uptime timestamp in microseconds. |
| `temperature_c` | Temperature reading in Celsius. |
| `humidity_percent` | Relative humidity reading. |
| `dht11_valid` | Indicates whether the DHT11 reading is valid. |
| `motion_detected` | PIR motion detection state. |
| `pir_valid` | Indicates whether the PIR reading is valid. |
| `light_raw` | Raw LDR analog reading. |
| `light_percent` | Converted light percentage. |
| `ldr_valid` | Indicates whether the LDR reading is valid. |

The HTTP boot ID and sequence number are transmitted through request headers. In stored telemetry, they may appear as optional fields such as `boot_id`, `sample_seq`, and `pir_edge`.

---

### **Related Documentation**

For more details, see:

- [`docs/architecture/http-mqtt-gateway.md`](docs/architecture/http-mqtt-gateway.md)
- [`docs/integration-testing/`](docs/integration-testing/)
- [`docs/build-verification/`](docs/build-verification/)

> [!NOTE]
> **Local Monitoring Deployment**
>
> EMQX provides the cloud-hosted MQTT broker. However, Telegraf, InfluxDB, Grafana, and the PHP Database Viewer run on the local demonstration computer. The monitoring platform is not deployed to a public cloud server.

---
## FreeRTOS Architecture

The project uses FreeRTOS to manage multiple operations independently. Each ESP32 node runs dedicated tasks for sensor acquisition and communication.

The Living Room node also handles HTTP requests from the other three rooms, MQTT communication, and servo motor control.

### **Task Design**

| Task | Responsibility |
|---|---|
| `sensor_task` | Reads temperature, humidity, and light sensor values. |
| PIR Monitoring | Checks the PIR sensor for motion detection. |
| HTTP Client Task | Sends sensor telemetry from Kitchen, Bathroom, and Bedroom to the Living Room gateway. |
| HTTP Server Task | Receives and processes telemetry requests from the three client nodes. |
| `mqtt_task` | Handles MQTT connection and telemetry publishing from the Living Room gateway. |
| `servo_task` | Processes servo commands and controls the SG90 motor. |

> [!NOTE]
> Task availability and responsibilities depend on the node's assigned role. The three client nodes handle HTTP telemetry transmission, while the Living Room node handles gateway communication and servo control.

### **Sensor Sampling**

The firmware uses periodic sensor acquisition to collect environmental information.

| Sensor | Function | Sampling Interval |
|---|---|---|
| DHT11 | Temperature and humidity monitoring | 2 seconds |
| PIR | Motion detection | 100 milliseconds |
| LDR | Light-level monitoring | 2 seconds |

---
## Inter-Task Communication

FreeRTOS queues and status flags are used to safely exchange information between different parts of the system.

| Mechanism | Communication | Purpose |
|---|---|---|
| Telemetry Queue | Sensor Task → HTTP/MQTT Task | Passes sensor readings without blocking sensor collection. |
| Gateway Queue | HTTP Gateway → MQTT Task | Passes readings received from remote rooms for MQTT publishing. |
| Servo Command Queue | MQTT Handler → Servo Task | Sends valid `LOCK` or `UNLOCK` commands to the servo task. |
| Status Flags | System Components → Status Logger | Keeps track of Wi-Fi, HTTP, MQTT, and system status. |
| Connection Events | Wi-Fi/MQTT → Tasks | Allows communication tasks to react when a connection is lost or restored. |

### Communication Flow

```mermaid
flowchart TD
    A[Kitchen / Bathroom / Bedroom]
    B[Sensor Task]
    C[Telemetry Queue]
    D[HTTP Client Task]
    E[Living Room Gateway]
    F[Telemetry Queue]
    G[MQTT Publishing Task]
    H[MQTT Broker]

    A --> B --> C --> D --> E --> F --> G --> H

    I[MQTT Command]
    J[Servo Command Queue]
    K[Servo Control Task]

    I --> J --> K
```

---
### Actual Hardware Setup

<p align="center">
  <img width="650" alt="Actual Smart Home Hardware Setup" src="https://github.com/user-attachments/assets/b370d55e-1bf2-43ba-8588-eae08c8c8ac7" />
</p>

<p align="center">
  <em>Figure: Actual hardware implementation of the four-room Smart Home Monitoring and Control System.</em>
</p>

## Hardware Components

Four ESP32 boards are assigned to four rooms to monitor temperature, humidity, motion, and light. The Living Room also uses a servo motor for door-lock control.

### 1. Microcontroller Boards

| Room | Development Board | Device ID |
|---|---|---|
| Kitchen | ESP32 DevKit V1 | `esp32-kitchen-01` |
| Bathroom | ESP32 DevKit V1 | `esp32-bathroom-01` |
| Bedroom | ESP32-S3 DevKitC-1 | `esp32s3-bedroom-01` |
| Living Room | ESP32-S3 DevKitC-1 | `esp32s3-livingroom-01` |

### 2. Sensors and Actuator

| Component | Quantity | Function |
|---|---:|---|
| DHT11 Sensor | 4 | Measures temperature and humidity. |
| PIR Motion Sensor | 4 | Detects movement in each room. |
| LDR | 4 | Detects changes in light intensity. |
| 10kΩ Resistor | 4 | Works with the LDR to measure light intensity. |
| SG90 Servo Motor | 1 | Controls the Living Room door-lock mechanism. |

> [!IMPORTANT]
> **DHT11 Hardware Substitution**
>
> The original project specification identifies DHT22 sensors. However, the actual implementation uses three-pin DHT11 modules across all four rooms.

### 3. Hardware Wiring Connections

The following describes how each component is physically connected to the development boards.

**A. DHT11 Temperature and Humidity Sensor**

Each room uses a three-pin DHT11 module.

| DHT11 Pin | Connection |
|---|---|
| VCC | ESP32 3.3V |
| DATA | ESP32 GPIO 4 |
| GND | ESP32 GND |

**B. PIR Motion Sensor**

Each PIR sensor is connected to its respective development board.

| PIR Pin | Connection |
|---|---|
| VCC | Sensor-rated power supply |
| OUT | ESP32 GPIO 18 |
| GND | ESP32 GND |

**C. LDR Light Sensor**

Each LDR uses a 10kΩ resistor to form a voltage-divider circuit.

**Wiring:**

| Component | Connection |
|---|---|
| LDR terminal 1 | 3.3V |
| LDR terminal 2 | ADC GPIO |
| 10kΩ resistor terminal 1 | Same ADC GPIO connection as the LDR |
| 10kΩ resistor terminal 2 | GND |

**Circuit Diagram:**

```text
       3.3V
         |
        LDR
         |
         +-------- ADC GPIO
         |
        10kΩ
         |
        GND
```

Each room has its own LDR and 10kΩ resistor.

**D. SG90 Servo Motor**

The SG90 servo is connected only to the Living Room ESP32-S3.

| Servo Wire | Connection |
|---|---|
| Orange / Yellow | ESP32-S3 GPIO 5 |
| Red | Arduino Uno 5V |
| Brown / Black | Arduino Uno GND |
| Common Ground | Arduino Uno GND connected to ESP32-S3 GND |

The Arduino Uno supplies power to the servo during the documented hardware test, while the ESP32-S3 controls its movement.

> [!NOTE]
> The servo and ESP32-S3 must share a common ground. A separate regulated 5V supply rated at least 1A is recommended for reliable servo operation.

---
## Pin Configuration

The following table summarizes the GPIO assignments used by each room.

| Component | Kitchen | Bathroom | Bedroom | Living Room |
|---|---:|---:|---:|---:|
| DHT11 DATA | GPIO 4 | GPIO 4 | GPIO 4 | GPIO 4 |
| PIR OUT | GPIO 18 | GPIO 18 | GPIO 18 | GPIO 18 |
| LDR Analog Output | GPIO 34 | GPIO 34 | GPIO 1 | GPIO 1 |
| Servo Signal | — | — | — | GPIO 5 |

> [!NOTE]
> - Kitchen and Bathroom use GPIO 34 for LDR readings because they use ESP32 DevKit V1 boards.
> - Bedroom and Living Room use GPIO 1 for LDR readings because they use ESP32-S3 boards.
> - Only the Living Room node uses the SG90 servo motor.

---

## Task Communication and Synchronization

The project uses FreeRTOS queues to exchange information between independent tasks.

### **Inter-Task Communication**

- Sensor tasks collect readings from the connected sensors.
- Sensor data is passed between tasks using queues.
- Communication tasks process and transmit the collected telemetry.
- The Living Room gateway validates incoming HTTP telemetry before forwarding it through MQTT.
- Servo commands are passed to the dedicated servo control task through a queue.

Using queues helps separate sensor acquisition from communication and actuator operations.

> [!NOTE]
> Queue-based communication helps prevent tasks from directly depending on one another's execution timing. It also allows the firmware to manage incoming data in a controlled manner.

---

## System State Machine

The system uses state-based handling for sensor readiness and door-lock control.

### **Door Lock State**

The SG90 servo simulates a door lock with two main positions:

| Command | Servo Position | State |
|---|---:|---|
| `LOCK` | 0° | Locked |
| `UNLOCK` | 90° | Unlocked |
| Automatic Relock | 0° | Locked |

After receiving an `UNLOCK` command, the servo automatically returns to the locked position after 10 seconds.

### **Door Lock State Diagram**

```mermaid
stateDiagram-v2
    [*] --> Locked

    Locked --> Unlocked: UNLOCK command
    Unlocked --> Locked: LOCK command
    Unlocked --> Locked: 10-second timeout
```
### **Node Readiness**

The readiness process helps identify whether the required components have initialized successfully.

**Node Readiness Flowchart**

```mermaid
flowchart LR
    A["System Startup"] --> B["Initialize ESP-IDF Components"]
    B --> C["Initialize GPIO and Sensors"]
    C --> D["Initialize FreeRTOS Tasks"]
    D --> E{"Initialization Successful?"}
    E -->|Yes| F["Node Ready"]
    E -->|No| G["Log Initialization Error"]
    G --> H["Retry or Handle Failure"]
    H --> E
    F --> I["Perform Assigned Operations"]
```
---
## Repository Structure

The project repository contains the firmware source code, configuration files, hardware documentation, and testing reports.

```text
BCA52_SmartHome_Monitoring_Control/
│
├── src/
│   ├── actuators/
│   │   └── servo.c
│   ├── certs/
│   │   └── emqxsl-ca.crt
│   ├── config/
│   │   ├── app_config.h
│   │   ├── room_config.h
│   │   ├── readiness.h
│   │   ├── gateway_config.example.h
│   │   └── gateway_settings.h
│   ├── http/
│   │   ├── http_gateway_client.c
│   │   ├── http_gateway_server.c
│   │   ├── telemetry_codec.c
│   │   └── gateway_peer.h
│   ├── mqtt/
│   │   └── mqtt_manager.c
│   ├── network/
│   │   └── wifi_manager.c
│   ├── sensors/
│   │   ├── dht11.c
│   │   ├── pir.c
│   │   ├── ldr.c
│   │   └── sensor_manager.c
│   ├── tasks/
│   │   ├── sensor_task.c
│   │   ├── http_client_task.c
│   │   ├── mqtt_task.c
│   │   ├── servo_task.c
│   │   └── telemetry_queue.h
│   ├── main.c
│   ├── CMakeLists.txt
│   └── idf_component.yml
│
├── pio_tests/
│   ├── test_gateway_peer/
│   ├── test_http_client_task/
│   ├── test_http_gateway_server/
│   ├── test_mqtt_task/
│   ├── test_sensor_manager/
│   ├── test_sensor_task/
│   ├── test_servo_task/
│   └── test_telemetry_codec/
│
├── docs/
│   ├── architecture/
│   ├── build-verification/
│   ├── hardware-testing/
│   ├── integration-testing/
│   ├── static-analysis/
│   └── unit-testing/
│
├── database-viewer/
│   └── index.php
│
├── scripts/
├── platformio.ini
├── dependencies.lock
├── sdkconfig.kitchen
├── sdkconfig.bathroom
├── sdkconfig.bedroom
├── sdkconfig.livingroom
└── README.md
```

> [!NOTE]
> Local credential files (`secrets.h` and `gateway_local.h`) are excluded from Git and must be configured separately.

---
## Getting Started

Follow these steps to set up and run the BCA52 Smart Home Monitoring and Control project.

### **1. Prerequisites**

Make sure the following software and tools are installed:

- Visual Studio Code
- PlatformIO IDE extension
- Git
- ESP-IDF through PlatformIO
- EMQX MQTT Broker
- Telegraf
- InfluxDB 3 Core
- Grafana
- PHP

The project also requires the ESP32 and ESP32-S3 development boards used for the four room nodes.

---

### **2. Clone the Repository**

Open PowerShell or the VS Code terminal and clone the repository:

    git clone https://github.com/candiceguinoo/BCA52_SmartHome_Monitoring_Control.git

Enter the project directory:

    cd BCA52_SmartHome_Monitoring_Control

Open the project in Visual Studio Code:

    code .

---

### **3. Configure Local Credentials**

The project uses local configuration files for sensitive information, such as Wi-Fi credentials and authentication settings.

> [!NOTE]
> Local credential files (`secrets.h` and `gateway_local.h`) are excluded from Git and must be configured separately.

Do not commit real Wi-Fi passwords, authentication tokens, or other private credentials to the repository.

---

### **4. Select a Room Environment**

The project contains four PlatformIO environments:

| Environment | Room | Board |
|---|---|---|
| `kitchen` | Kitchen | ESP32 |
| `bathroom` | Bathroom | ESP32 |
| `bedroom` | Bedroom | ESP32-S3 |
| `livingroom` | Living Room | ESP32-S3 |

Each environment contains the configuration needed for its corresponding room node.

---

### **5. Build the Firmware**

The firmware can be compiled for each room using PlatformIO.

**Kitchen**

    pio run -e kitchen

**Bathroom**

    pio run -e bathroom

**Bedroom**

    pio run -e bedroom

**Living Room**

    pio run -e livingroom

> [!TIP]
> A successful compilation should end with a `SUCCESS` message.

---

### **6. Connect the Hardware**

Connect the required sensors to their corresponding ESP32 or ESP32-S3 board.

The system uses:

- DHT11 for temperature and humidity monitoring.
- LDR for light monitoring.
- PIR sensor for motion detection.
- SG90 servo motor for Living Room door-lock control.

Connect the board to the computer through USB before uploading its firmware.

---

### **7. Upload the Firmware**

Upload the firmware according to the room connected to the computer.

**Kitchen**

    pio run -e kitchen -t upload

**Other Rooms**

    pio run -e bathroom -t upload
    pio run -e bedroom -t upload
    pio run -e livingroom -t upload

Make sure the correct physical board is connected before uploading the firmware.

---

### **8. Monitor the Device**

After uploading, open the serial monitor:

    pio device monitor -b 115200

The terminal should display startup information and sensor activity.

Example output:

    SMART HOME MONITORING AND CONTROL
    Room ID: 2
    Device ID: esp32-bathroom-01

The exact Room ID and Device ID depend on the firmware environment uploaded to the board.

---

### **9. Start the Local Monitoring Services**

The monitoring system requires the local data-monitoring services to be running on the demonstration computer.

The telemetry follows this pipeline:

    Room Sensors
         │
         ▼
    ESP32 / ESP32-S3
         │
         │ HTTP
         ▼
    Living Room Gateway
         │
         │ MQTT
         ▼
      EMQX Cloud
         │
         ▼
      Telegraf
         │
         ▼
      InfluxDB
         │
         ▼
       Grafana

The Living Room ESP32-S3 acts as the central HTTP-to-MQTT gateway for the Kitchen, Bathroom, and Bedroom nodes.

> [!NOTE]
> EMQX Cloud provides the MQTT broker, while Telegraf, InfluxDB, Grafana, and the PHP Database Viewer run locally on the demonstration computer.

---

### **10. Open the Monitoring Dashboard**

Once the nodes and local monitoring services are running, open Grafana in a web browser:

    http://127.0.0.1:3000/

The Grafana dashboard displays sensor information from the Kitchen, Bathroom, Bedroom, and Living Room.

The current implementation runs locally on the project laptop and is not deployed to a public cloud server.

---
## Building the Project

Each room has its own PlatformIO environment:

```powershell
pio run -e kitchen
pio run -e bathroom
pio run -e bedroom
pio run -e livingroom
pio run                      # builds all four
```

### Upload and Monitor

Upload and monitor the boards using their assigned COM ports. Replace `COMx` with the actual port of the connected board.

```powershell
pio run -e kitchen    -t upload --upload-port COMx
pio run -e bathroom   -t upload --upload-port COMx
pio run -e bedroom    -t upload --upload-port COMx
pio run -e livingroom -t upload --upload-port COMx

pio device monitor -b 115200 -p COMx
```

On boot, each node logs its room, device ID, target chip, and an ELF SHA-256 prefix, which identifies the firmware that is running.

Build results are recorded in [`docs/build-verification/four-environment-build.md`](docs/build-verification/four-environment-build.md).

> [!NOTE]
> **Flash-Size Note:** The Living Room application used approximately 97% of its 1 MiB application partition at the last recorded build.

--- 
## Project Documentation

This section presents the actual hardware implementation, software monitoring dashboards, database records, and MQTT communication of the Smart Home Monitoring and Control System.

### 1. Hardware Documentation

The following images show the actual hardware implementation of each room node.

**Kitchen**

<p align="center">
  <img src="https://github.com/user-attachments/assets/ecd10eef-1a1b-4e26-8634-319214a7e73d" width="700" alt="Kitchen Hardware Setup">
</p>
<p align="center"><em>Figure 1. Actual hardware setup of the Kitchen ESP32 sensor node.</em></p>

**Bathroom**

<p align="center">
  <img src="https://github.com/user-attachments/assets/b7c8c88e-c9a9-4e21-abcc-3788ff12336f" width="700" alt="Bathroom Hardware Setup">
</p>
<p align="center"><em>Figure 2. Actual hardware setup of the Bathroom ESP32 sensor node.</em></p>

**Bedroom**

<p align="center">
  <img src="https://github.com/user-attachments/assets/7fa8fa98-b48b-440f-8bf7-55cb41c5e27f" width="700" alt="Bedroom Hardware Setup">
</p>
<p align="center"><em>Figure 3. Actual hardware setup of the Bedroom ESP32-S3 sensor node.</em></p>

**Living Room**

<p align="center">
  <img src="https://github.com/user-attachments/assets/7021977c-9004-44c8-acf1-c195efe137bd" width="700" alt="Living Room Hardware Setup">
</p>
<p align="center"><em>Figure 4. Actual hardware setup of the Living Room ESP32-S3 node with servo door lock.</em></p>

### 2. Software Monitoring and Visualization

This section presents the software interfaces used to monitor sensor readings, visualize room conditions, and view stored telemetry data.

**2.1 Room Sensor Monitoring**

<p align="center">
  <img src="https://github.com/user-attachments/assets/7ce4795b-28b2-4f5d-91d3-f34a2f4a0396" width="550" alt="Room Sensor Monitoring Dashboard">
</p>

<p align="center"><em>Figure 5. Temperature, humidity, light, and motion readings across all four rooms.</em></p>

**2.2 Live Motion Monitoring**

<p align="center">
  <img src="https://github.com/user-attachments/assets/f95d1fe4-bb75-4516-bd74-953bf008aa83" width="550" alt="Live Motion Monitoring">
</p>

<p align="center"><em>Figure 6. Live motion detection records with corresponding timestamps.</em></p>

**2.3 Grafana Dashboard**

<p align="center">
  <img src="https://github.com/user-attachments/assets/58a135e6-3129-4ee7-a7fc-4c97ef4a25ea" width="550" alt="Grafana Dashboard">
</p>

<p align="center"><em>Figure 7. Grafana visualization of average sensor readings per room.</em></p>

**2.4 Smart Home Database Viewer**

<p align="center">
  <img src="https://github.com/user-attachments/assets/692b5437-1856-45d9-9ba9-c23dfb4841c7" width="700" alt="Smart Home Database Records">
</p>
<p align="center"><em>Figure 8. Stored sensor records with their corresponding timestamps.</em></p>

<p align="center">
  <img src="https://github.com/user-attachments/assets/706033b7-1ff6-4be0-a6fd-1aee2dd6169f" width="700" alt="Smart Home Database Viewer - Overview">
</p>
<p align="center"><em>Figure 9. Smart Home Database Viewer displaying the database interface.</em></p>

**2.5 EMQX Cloud Broker**

<p align="center">
  <img src="https://github.com/user-attachments/assets/1295328d-b8fa-4ad9-aeab-684643bea783" width="550" alt="EMQX Cloud Dashboard">
</p>

<p align="center"><em>Figure 9. EMQX Cloud broker used for MQTT communication.</em></p>

### 3. MQTT Communication and Servo Control

**3.1 MQTTX Telemetry and Command Monitoring**

<p align="center">
  <img src="https://github.com/user-attachments/assets/70442e47-be70-4787-bca1-238546bbfadb" width="550" alt="MQTTX Communication Monitoring">
</p>

<p align="center"><em>Figure 10. MQTTX monitoring room telemetry and servo control commands through EMQX Cloud.</em></p>

**3.2 Serial Monitor Logs**

The following terminal logs demonstrate successful MQTT message publishing, servo command reception, and automatic door relocking.

```text
Published sensor data. Message ID: 56419
MQTT message published successfully

Received servo command: UNLOCK
Servo moved to 90 degrees
Door unlock position selected

I (79092) SERVO_TASK: Automatic door relock timeout
I (79092) SERVO: Servo moved to 0 degrees
I (79092) SERVO_TASK: Door automatically locked
```
> [!NOTE]
> Detailed hardware testing reports are available in [docs/hardware-testing/](docs/hardware-testing/).
>
> Integration testing reports are available in [docs/integration-testing/](docs/integration-testing/).
>
> Build verification results are available in [docs/build-verification/](docs/build-verification/).
---
## Unit Testing

Host-native unit tests are used to verify selected hardware-independent application logic without requiring physical ESP32 boards. The tests use the **Unity** framework through PlatformIO's native platform. 

### Running the Unit Tests

Run the tests using the following commands:

```powershell
pio test -e native
pio test -e native_livingroom -f test_http_gateway_server
```

### Test Suites and Coverage

The project includes eight test suites, with the Living Room HTTP gateway suite also tested under a separate environment.

| Test Suite | Test Cases | Coverage |
|---|---:|---|
| `test_gateway_peer` | 7 | IPv4 and IPv4-mapped IPv6 peer validation |
| `test_http_client_task` | 4 | HTTP client task initialization and failure handling |
| `test_http_gateway_server` | 1 | HTTP gateway server initialization |
| `test_mqtt_task` | 3 | MQTT task initialization and failure handling |
| `test_sensor_manager` | 4 | Sensor manager initialization and validation |
| `test_sensor_task` | 1 | Sensor task initialization |
| `test_servo_task` | 1 | Servo task initialization |
| `test_telemetry_codec` | 8 | Telemetry JSON encoding and decoding |
| `test_http_gateway_server` (Living Room) | 2 | Living Room gateway task creation and initialization |
| **Total** | **31** | **All tests passed** |

### Test Results

The following screenshots show the results of the unit tests:

**1. Native Test Environment**
- Command: `pio test -e native`

<img width="973" height="275" alt="Native Test Results" src="https://github.com/user-attachments/assets/619c7cdd-4141-4d7d-b0cf-79c4a83429d1" />

**2. Living Room Native Test Environment**
- Command: `pio test -e native_livingroom -f test_http_gateway_server`

<img width="917" height="111" alt="Living Room Native Test Results" src="https://github.com/user-attachments/assets/2664853d-595f-430a-a60e-5d946f13a76e" />

**Recorded Result:** 31 test cases passed successfully, with 0 failures.

The results were obtained using the PlatformIO Native test environment and the separate Living Room Native test environment.

Detailed test reports are available in [`docs/unit-testing/`](docs/unit-testing/).

---
## Static Analysis

Static analysis is performed using **Cppcheck** through PlatformIO's `pio check` command to identify potential code issues and improve code quality across all four room environments.

### Running Static Analysis

Run the following commands to analyze each environment:

```powershell
pio check -e kitchen
pio check -e bathroom
pio check -e bedroom
pio check -e livingroom
```

### Static Analysis Results

Static analysis was performed using **PlatformIO Check (`pio check`)** with **Cppcheck** across all four room environments.

| Environment | Tool | Status |
|:---|:---|:---:|
| Kitchen | Cppcheck | PASS |
| Bathroom | Cppcheck | PASS |
| Bedroom | Cppcheck | PASS |
| Living Room | Cppcheck | PASS |

#### Static Analysis Screenshots

**Kitchen**

<p align="center">
  <img width="400" alt="Kitchen Static Analysis" src="https://github.com/user-attachments/assets/877d8e8c-7bcb-4c9c-86db-7798ddd3cadf" />
</p>

**Bathroom**

<p align="center">
  <img width="400" alt="Bathroom Static Analysis" src="https://github.com/user-attachments/assets/4ee413fe-ec00-4803-bac4-0c48003774e2" />
</p>

**Bedroom**

<p align="center">
  <img width="400" alt="Bedroom Static Analysis" src="https://github.com/user-attachments/assets/a5a3cbcb-3e29-4d48-bc47-ea94335c7b05" />
</p>

**Living Room**

<p align="center">
  <img width="400" alt="Living Room Static Analysis" src="https://github.com/user-attachments/assets/cf1b08a6-dbf8-46b3-bd76-81a11518e5cd" />
</p>

**Recorded Result:** All four room environments successfully passed static analysis using Cppcheck.

Detailed reports and supporting documentation are available in [`docs/static-analysis/`](docs/static-analysis/).

---
## Functional Verification

Testing was performed using physical ESP32 and ESP32-S3 boards. Supporting evidence and test reports are stored in [`docs/`](docs/).

### Functional Test Results

| Area | Evidence | Result |
|---|---|---|
| Build | Four PlatformIO environments | **Pass** – All four environments compiled successfully. |
| Sensors | Per-room DHT11, PIR, and LDR tests (12 documents) | All sensors responded during testing. DHT11 had occasional timeouts. |
| Servo | `livingroom-servo-test.md`, `livingroom-servo-restart-recovery-test.md` | `UNLOCK` moves the servo to 90°, `LOCK` moves it to 0°, and it automatically locks again after 10 seconds. |
| Four-room Telemetry | `four-room-mqtt-integration-test.md`, `four-room-continuous-mqtt-monitoring-test.md` | All four rooms sent data with the correct room and device IDs. |
| Recovery | Living Room restart and Telegraf stop/restart tests | Services recovered without uploading the firmware again. |
| End-to-End | MQTT, InfluxDB, Grafana, and PHP Viewer tests | Data was visible across the monitoring system. |

### Monitoring Endpoints

The following services run on the host laptop:

| Service | Address |
|---|---|
| Grafana | `http://localhost:3000/d/bca52-live?from=now-5m&to=now&refresh=5s` |
| PHP Database Viewer | `http://127.0.0.1:8080/` |
| InfluxDB | `http://127.0.0.1:8181` |

**InfluxDB Database:** `smarthome`

**InfluxDB Table:** `smart_home_telemetry`

> [!NOTE]
> Results that could not be confirmed during testing are discussed under [Limitations](#limitations).

---
## Engineering Decisions

| Area | Engineering Decision | Reason |
|:---|:---|:---|
| **System Architecture** | Used four ESP32-based nodes, each assigned a unique room ID and device ID. | Allows independent monitoring of the four rooms. |
| **Communication** | Designated the Living Room node as the central HTTP gateway. Kitchen, Bathroom, and Bedroom send telemetry through HTTP POST requests. | Centralizes communication and MQTT publishing. |
| **Task Management** | Separated sensor acquisition, HTTP communication, MQTT publishing, and servo control into dedicated FreeRTOS tasks. | Improves task organization and independent operation. |
| **Sensor Sampling** | Set PIR polling to 100 ms and DHT11/LDR sampling to 2 seconds. | Provides faster motion detection while balancing sensor and system workload. |
| **Data Handling** | Used bounded FreeRTOS queues, retry delays, and stale telemetry handling. | Helps control memory usage and manage temporary communication failures. |
| **Data Storage** | Used Telegraf to collect MQTT messages and InfluxDB to store time-series telemetry. | Provides centralized collection and storage of sensor readings. |
| **Data Visualization** | Used Grafana and a PHP Database Viewer to display collected data. | Makes room conditions and recorded sensor readings easier to monitor. |
| **Hardware Selection** | Used ESP32 and ESP32-S3 boards with DHT11, PIR, and LDR sensors. Retained three-pin DHT11 modules across all rooms. | Maintains consistent hardware across the four nodes. |
| **Actuator Control** | Used an SG90 servo for the Living Room door lock, with a separate 5V supply and common ground. | Provides more suitable power for servo operation. |
| **Deployment** | Hosted Telegraf, InfluxDB, Grafana, and the PHP viewer locally, while using EMQX Cloud as the MQTT broker. | Separates local monitoring services from cloud-based MQTT communication. |

---

## Limitations

1. **Local Deployment:** InfluxDB, Telegraf, Grafana, and the PHP Database Viewer run on a local computer.
2. **Gateway Dependency:** The other three rooms depend on the Living Room ESP32 to forward telemetry to the MQTT broker.
3. **Gateway Address:** Changes to the local network may require updating the gateway IP configuration.
4. **RAM-Based Queues:** Queued readings are lost when a board restarts or loses power.
5. **Duplicate and Lost Readings:** The system does not guarantee exactly-once delivery. Some readings may be duplicated or lost during communication failures.
6. **HTTP Security:** Client-to-gateway communication uses HTTP and does not encrypt request contents.
7. **DHT11 Limitations:** DHT11 sensors have limited accuracy and may experience occasional communication errors.
8. **Power Requirements:** The SG90 servo needs a suitable 5V power supply to operate reliably.
9. **Network Dependency:** MQTT communication through EMQX Cloud requires an internet connection.
10. **Gateway Verification:** The updated HTTP-to-MQTT gateway architecture requires completed configuration and end-to-end hardware testing.
11. **Wokwi Simulation:** No Wokwi simulation configuration is currently included in the repository.

---
## Future Improvements

- Deploy InfluxDB and Grafana to a cloud-hosted environment.
- Implement HTTPS between the ESP32 client nodes and the Living Room gateway.
- Add persistent storage for queued telemetry.
- Implement a backup gateway.
- Improve DHT11 communication reliability and error handling.
- Add notifications for unusual sensor readings.
- Improve dashboard accessibility and remote authentication.
- Create and test a Wokwi simulation.
- Add more sensors and smart home actuators.
- Perform longer testing under different network conditions.

---

## References and Acknowledgments

### References

- [Espressif Systems – ESP-IDF Documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/)
- [FreeRTOS Documentation](https://www.freertos.org/)
- [PlatformIO Documentation](https://docs.platformio.org/)
- [Unity Test Framework](https://github.com/ThrowTheSwitch/Unity)
- [EMQX Documentation](https://docs.emqx.com/)
- [InfluxDB Documentation](https://docs.influxdata.com/)
- [Telegraf Documentation](https://docs.influxdata.com/telegraf/)
- [Grafana Documentation](https://grafana.com/docs/)
- [PHP Documentation](https://www.php.net/docs.php)
- [Wokwi Documentation](https://docs.wokwi.com/)

### Acknowledgments

Asst. Prof. Paul Rodolf P. Castor, M.Sc.

AI assistance (Claude, by Anthropic, and ChatGPT, by OpenAI) was used for setup guidance, code review, troubleshooting, and documentation drafting. The hardware implementation, testing, and results are my own.
