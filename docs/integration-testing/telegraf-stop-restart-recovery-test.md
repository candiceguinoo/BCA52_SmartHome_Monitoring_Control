
# End-to-End SmartHome System Verification

**Date:** December 14, 2026  
**Result:** PASS

## Objective

Verify that the complete SmartHome monitoring system operates correctly, from the four ESP32 sensor nodes to MQTT communication, data ingestion, visualization, and database access.

## System Architecture

The system uses the following data pipeline:

```text
Four ESP32 Room Nodes
        |
        v
   EMQX Cloud MQTT
        |
        v
     Telegraf
        |
        v
   InfluxDB 3 Core
        |
        +------------------+
        |                  |
        v                  v
     Grafana         PHP Database Viewer
```

## Test Procedure

1. Confirmed that all four ESP32 nodes were publishing sensor telemetry to EMQX Cloud.
2. Verified incoming MQTT messages through MQTTX for the Kitchen, Bathroom, Bedroom, and Living Room.
3. Confirmed that Telegraf was receiving MQTT telemetry and forwarding data to InfluxDB.
4. Queried InfluxDB to verify that all four rooms had recent sensor records.
5. Opened the SmartHome Monitoring Dashboard in Grafana and checked all ten visualization panels.
6. Opened the PHP Database Viewer and verified room summaries, database records, search, room filtering, pagination, sensor validity indicators, and Philippine Time timestamps.
7. Confirmed that the displayed data was consistent with the incoming sensor telemetry and stored database records.

## MQTT Verification

All four ESP32 nodes successfully published telemetry to their corresponding MQTT topics.

| Room ID | Room Name | Device ID | Result |
|---|---|---|---|
| 1 | Kitchen | `esp32-kitchen-01` | PASS |
| 2 | Bathroom | `esp32-bathroom-01` | PASS |
| 3 | Bedroom | `esp32s3-bedroom-01` | PASS |
| 4 | Living Room | `esp32s3-livingroom-01` | PASS |

MQTT messages were successfully observed through MQTTX.

## InfluxDB Verification

The following SQL query was executed to verify recent database records:

```sql
SELECT room_id, COUNT(*) AS total_readings
FROM smart_home_telemetry
WHERE time >= now() - INTERVAL '1' MINUTE
GROUP BY room_id
ORDER BY room_id;
```

Observed results:

| Room ID | Room Name | Readings |
|---|---|---:|
| 1 | Kitchen | 6 |
| 2 | Bathroom | 6 |
| 3 | Bedroom | 6 |
| 4 | Living Room | 6 |
| | **Total** | **24** |

All four rooms successfully stored recent telemetry in InfluxDB 3 Core, with 24 total readings observed within the one-minute query window.

## Grafana Verification

The SmartHome Monitoring Dashboard was opened and all ten panels were checked.

The following visualizations displayed accurate data:

1. Temperature per Room
2. Humidity per Room
3. Light Level per Room
4. Motion Detection per Room
5. Average Temperature
6. Average Humidity
7. Average Light Level
8. Current Motion Status per Room
9. Sensor Validity Status per Room
10. Total Readings per Room

The dashboard accurately displayed sensor readings and room statuses for all four rooms.

## PHP Database Viewer Verification

The local PHP Database Viewer was opened and verified successfully.

The following features were tested:

- Four-room sensor summary cards.
- Latest temperature, humidity, light, and motion readings.
- Database record display.
- Room filtering.
- Device ID search.
- Record pagination.
- DHT11, PIR, and LDR validity indicators.
- Timestamp conversion from UTC to Philippine Time (PHT).
- Automatic page refresh every ten seconds.

The database records and room summaries displayed correctly.

PHP syntax validation was also performed:

```powershell
php -l database-viewer/index.php
```

Result:

```text
No syntax errors detected in database-viewer/index.php
```

## Conclusion

**PASS.** The complete SmartHome monitoring system successfully passed end-to-end verification. All four ESP32 nodes published telemetry through EMQX Cloud, Telegraf successfully forwarded the data to InfluxDB, and all 24 recent readings were present in the database during verification. Grafana accurately displayed all ten dashboard panels, while the PHP Database Viewer successfully displayed the stored records and its supported filtering, pagination, and timestamp features.

The complete data pipeline was verified to be operational across the four monitored rooms.
