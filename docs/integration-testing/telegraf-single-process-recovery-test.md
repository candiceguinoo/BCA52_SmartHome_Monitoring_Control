# Telegraf Single-Process Recovery Test

## Test Objective
Verify that the SmartHome monitoring pipeline continues receiving and displaying telemetry from all four ESP32 devices after removing a duplicate Telegraf process.

## Test Configuration
- Telegraf Version: 1.40.4
- Configuration File: `C:\Telegraf\config\smarthome.conf`
- MQTT Client ID: `telegraf-smarthome-collector`
- InfluxDB Database: `smarthome`
- Grafana Refresh Interval: 10 seconds
- Test Date: December 14, 2026

## Test Procedure
1. Check whether InfluxDB and Telegraf processes are running.
2. Identify the command lines of all Telegraf processes.
3. Confirm whether multiple processes are using the same configuration.
4. Query InfluxDB for the number of readings received from each room during the previous minute.
5. Identify the duplicate Telegraf process.
6. Stop only the newer duplicate process while keeping the older process running.
7. Verify that only one Telegraf process remains.
8. Query InfluxDB again to verify continued telemetry ingestion.
9. Open the Grafana dashboard and observe whether its panels continue updating.

## Actual Results

### Initial Process Check
- InfluxDB was running.
- Two Telegraf processes were detected:
  - PID 39328, started at 10:32:50 AM.
  - PID 31708, started at 10:37:03 AM.
- Both processes used the same Telegraf executable, configuration file, and debug option.

### Initial InfluxDB Verification

| Room | Readings in Previous Minute |
|---|---:|
| Kitchen | 5 |
| Bathroom | 5 |
| Bedroom | 5 |
| Living Room | 5 |

### Duplicate Process Cleanup
- The newer Telegraf process (PID 31708) was stopped.
- The older process (PID 39328) remained running.
- A subsequent process check confirmed that only one Telegraf process remained.

### Post-Cleanup InfluxDB Verification

| Room | Readings in Previous Minute |
|---|---:|
| Kitchen | 3 |
| Bathroom | 3 |
| Bedroom | 3 |
| Living Room | 3 |

### Grafana Verification
- The existing SmartHome Monitoring Dashboard remained accessible.
- Dashboard panels continued receiving updated readings.
- Automatic dashboard refresh remained functional at the configured 10-second interval.
- All four rooms continued contributing telemetry.

## Conclusion
**PASS** - The duplicate Telegraf process was identified and removed while retaining the original collector. InfluxDB continued receiving telemetry from all four ESP32 devices, and Grafana continued displaying updated readings after the cleanup.

The test confirms that the monitoring pipeline remained operational with a single Telegraf process.
