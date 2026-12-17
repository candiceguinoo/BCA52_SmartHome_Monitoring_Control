# Four-Room HTTP-to-MQTT Gateway

## Architecture

Kitchen, Bathroom, and Bedroom sample their local sensors and send the existing
telemetry JSON to the Living Room over HTTP:

```text
Kitchen ──HTTP──┐
Bathroom ─HTTP──┼──> Living Room HTTP server ──> MQTT/TLS ──> EMQX
Bedroom ─HTTP──┘                                      └──> Telegraf/InfluxDB
Living Room sensors ──────────────────────────────────┘
```

Only the `livingroom` environment starts the MQTT client and MQTT publishing
task. The other three environments start the HTTP telemetry client instead.
Living Room continues to run its existing GPIO5 servo task and servo command
subscription.

The HTTP endpoint is `POST /api/v1/telemetry`. The gateway accepts telemetry
only from its configured IPv4 subnet, checks the exact room/device identity,
and requires a unique token for each client node.

## Local network configuration

The Living Room gateway address must be reserved in the router or otherwise
kept stable. The address was not available during implementation, so the
firmware deliberately does not choose a default IP.

1. Copy `src/config/gateway_config.example.h` to
   `src/config/gateway_local.h`.
2. Set `SMART_HOME_GATEWAY_HOST` to the reserved IPv4 address or a hostname
   that resolves to that IPv4 address, and leave the port at `80` unless the
   network requires another value.
3. Configure three different high-entropy values:
   `SMART_HOME_GATEWAY_TOKEN_KITCHEN`,
   `SMART_HOME_GATEWAY_TOKEN_BATHROOM`, and
   `SMART_HOME_GATEWAY_TOKEN_BEDROOM`. Each must be at least 32 characters.
4. Keep `gateway_local.h` out of Git and do not paste token values into logs or
   support messages. `.gitignore` excludes this local file. The Living Room
   image contains all three tokens; each client image contains only its own
   token.

Without a host and that node's token, a client HTTP task will not start.
Without all three tokens, the gateway HTTP server will not start. These are
intentional fail-closed conditions; sensor acquisition and Living Room MQTT
telemetry can still run.

The local HTTP connection is not encrypted. Subnet filtering and per-device
tokens reduce unauthorized requests but do not protect tokens from a device
or observer with access to the same LAN. Use a trusted network; use HTTPS if
the local-network threat model requires confidentiality.

## Payload and identity

The HTTP body uses the same fields and JSON types already sent to MQTT:

`room_id`, `device_id`, `timestamp_us`, `temperature_c`, `humidity_percent`,
`dht11_valid`, `motion_detected`, `pir_valid`, `light_raw`, `light_percent`,
and `ldr_valid`.

The gateway forwards the decoded reading using the existing topic format:

`smarthome/rooms/{room_id}/devices/{device_id}/telemetry`

The HTTP boot ID and sequence number are request headers, not JSON fields, so
they do not alter the MQTT payload, Telegraf mapping, database schema, or
dashboard queries. The gateway acknowledges accepted requests with HTTP 202.
Repeated requests with the same boot ID and sequence are acknowledged without
being queued twice; older sequence numbers are rejected.

## Queueing and recovery

- Each client has a 32-reading RAM backlog and retries failed requests with
  exponential backoff from 500 ms to 5 seconds.
- Client readings older than 30 seconds are discarded with a warning instead
  of being delivered as stale telemetry.
- The gateway uses the sensor queue as a shared local/remote MQTT forwarding
  queue. MQTT publishing does not dequeue while disconnected; queued entries
  are retained until reconnect or until their 30-second age limit.
- If the gateway queue is full, HTTP returns 503 so the client retains and
  retries the reading. If a client-side queue fills, the sensor task logs
  dropped readings. These queues are bounded and RAM-only.
- A node reboot clears its client backlog. A gateway reboot clears queued
  telemetry and duplicate-detection state. A reboot after an HTTP 202 but
  before MQTT forwarding can therefore lose that accepted reading; this is
  not a persistent or exactly-once delivery system.

PIR continues to be sampled every 100 ms independently of DHT11/LDR sampling.
PIR changes enter the queue immediately; complete sensor readings continue at
the existing 2-second sensor interval. No atomic four-node snapshot is
provided: each room reports independently.

## Monitoring stack compatibility

The MQTT JSON field names, types, room identities, topics, QoS 1, broker TLS
certificate, Telegraf subscriptions, InfluxDB measurement, and PHP/Grafana
query schema remain unchanged. The external Telegraf configuration is not
modified by this change.

## Build and upload

Build all four environments:

```powershell
pio run -e kitchen
pio run -e bathroom
pio run -e bedroom
pio run -e livingroom
```

When local address/token configuration is complete and hardware upload is
intended, the previously supplied ports can be used:

```powershell
pio run -e kitchen -t upload --upload-port COM7
pio run -e bathroom -t upload --upload-port COM13
pio run -e bedroom -t upload --upload-port COM11
pio run -e livingroom -t upload --upload-port COM4
```

## Hardware validation checklist

1. Reserve the Living Room DHCP address and configure `gateway_local.h`.
2. Build all four environments and upload each board only when ready.
3. Confirm Living Room logs that its HTTP endpoint is listening and that its
   MQTT connection is established.
4. Confirm each client logs that the gateway accepted telemetry. Trigger PIR
   separately on each node and verify the corresponding room/device topic and
   `motion_detected`/`pir_valid` values in the MQTT subscriber and dashboard.
5. Temporarily interrupt MQTT and confirm the gateway retains recent readings,
   then forwards them after reconnect. Confirm stale entries are reported.
6. Exercise LOCK, UNLOCK, and the 10-second automatic relock on the Living Room
   servo.

Successful compilation alone does not verify DHCP reservation, HTTP
connectivity, token matching, MQTT delivery, database ingestion, dashboard
refresh, or physical sensor operation.
