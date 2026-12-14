
# Telegraf Stop-and-Restart Recovery Test

**Date:** December 14, 2026  
**Result:** PASS

## Objective

Verify that the SmartHome data pipeline recovers after Telegraf is stopped and restarted, without restarting the four ESP32 nodes or InfluxDB.

## Test Procedure

1. Confirmed that all four ESP32 nodes were publishing telemetry to EMQX.
2. Confirmed that one Telegraf process was running.
3. Stopped the Telegraf process temporarily.
4. Verified that all four rooms continued publishing telemetry to MQTTX while Telegraf was stopped.
5. Restarted Telegraf using the existing SmartHome configuration.
6. Verified successful connections to EMQX and InfluxDB.
7. Queried InfluxDB for records received within the last minute.
8. Checked Grafana and confirmed that dashboard readings resumed updating.

## InfluxDB Verification

Query:

```sql
SELECT room_id, COUNT(*) AS total_readings
FROM smart_home_telemetry
WHERE time >= now() - INTERVAL '1' MINUTE
GROUP BY room_id
ORDER BY room_id;
```

Observed results:

| Room | Room Name | Readings |
|---|---|---:|
| 1 | Kitchen | 5 |
| 2 | Bathroom | 5 |
| 3 | Bedroom | 5 |
| 4 | Living Room | 6 |

All four rooms successfully resumed sending records to InfluxDB.

## Telegraf Recovery

After restarting Telegraf, the logs confirmed:

- Successful connection to `outputs.influxdb_v3`.
- Successful MQTT connection to the EMQX Cloud broker.
- MQTT telemetry collection resumed.

## Grafana Verification

The SmartHome Monitoring Dashboard resumed updating its sensor readings after Telegraf restarted.

## Conclusion

**PASS.** The SmartHome monitoring pipeline successfully recovered after a Telegraf interruption. All four ESP32 nodes continued publishing telemetry during the interruption, and data ingestion resumed after Telegraf reconnected. Grafana also resumed displaying updated readings without requiring an ESP32 restart or an InfluxDB restart.
