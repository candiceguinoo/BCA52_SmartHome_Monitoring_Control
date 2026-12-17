
<?php

$token = getenv('INFLUX_TOKEN');

$records = [];
$latestRooms = [];
$error = null;
$totalRecords = 0;
$databaseTotal = 0;

$selectedRoom = $_GET['room'] ?? 'all';
$search = trim($_GET['search'] ?? '');
$page = max(1, (int)($_GET['page'] ?? 1));

$allowedRooms = ['all', '1', '2', '3', '4'];

if (!in_array($selectedRoom, $allowedRooms, true)) {
    $selectedRoom = 'all';
}

$search = preg_replace('/[^a-zA-Z0-9_-]/', '', $search);

$limit = 25;
$offset = ($page - 1) * $limit;

$roomNames = [
    '1' => 'Kitchen',
    '2' => 'Bathroom',
    '3' => 'Bedroom',
    '4' => 'Living Room'
];

/* HTML escaping */
function h($value) {
    return htmlspecialchars(
        (string)($value ?? '—'),
        ENT_QUOTES,
        'UTF-8'
    );
}

/* Convert database timestamps to Philippine Time */
function formatPhilippineTime($value) {

    if (!$value) {
        return '—';
    }

    try {

        $date = new DateTimeImmutable(
            $value,
            new DateTimeZone('UTC')
        );

        return $date
            ->setTimezone(new DateTimeZone('Asia/Manila'))
            ->format('M d, Y h:i:s A') . ' PHT';

    } catch (Exception $e) {
        return $value;
    }
}

/* InfluxDB SQL API */
function influxQuery($token, $query) {

    $payload = json_encode([
        'db' => 'smarthome',
        'q' => $query,
        'format' => 'json'
    ]);

    $ch = curl_init(
        'http://127.0.0.1:8181/api/v3/query_sql'
    );

    curl_setopt_array($ch, [
        CURLOPT_POST => true,
        CURLOPT_POSTFIELDS => $payload,
        CURLOPT_HTTPHEADER => [
            'Authorization: Bearer ' . $token,
            'Content-Type: application/json',
            'Accept: application/json'
        ],
        CURLOPT_RETURNTRANSFER => true,
        CURLOPT_TIMEOUT => 15
    ]);

    $response = curl_exec($ch);
    $httpCode = curl_getinfo($ch, CURLINFO_HTTP_CODE);

    if ($response === false) {

        $message = curl_error($ch);

        curl_close($ch);

        throw new Exception(
            'Connection error: ' . $message
        );
    }

    curl_close($ch);

    if ($httpCode !== 200) {
        throw new Exception(
            'InfluxDB returned HTTP ' . $httpCode . ': ' . $response
        );
    }

    $decoded = json_decode($response, true);

    if (!is_array($decoded)) {
        throw new Exception(
            'Invalid JSON response from InfluxDB.'
        );
    }

    if (array_is_list($decoded)) {
        return $decoded;
    }

    if (isset($decoded['results']) && is_array($decoded['results'])) {
        return $decoded['results'];
    }

    return [$decoded];
}

/* Pagination URL */
function pageUrl($page, $room, $search) {

    return '?' . http_build_query([
        'room' => $room,
        'search' => $search,
        'page' => $page
    ]);
}

/* Convert boolean-like values */
function isTrueValue($value) {

    return in_array(
        strtolower(trim((string)$value)),
        ['1', 'true', 'yes'],
        true
    );
}

function sensorValue($row, $field, $valid, $suffix = '') {
    if (isTrueValue($row['stale'] ?? false)) return 'Stale Data';
    if (!isTrueValue($row[$valid] ?? false) || !isset($row[$field])) return 'Sensor Error';
    return h($row[$field]) . $suffix;
}

/* Sensor validity badges */
function statusBadge(
    $value,
    $trueLabel = 'VALID',
    $falseLabel = 'INVALID'
) {

    if ($value === null || $value === '') {
        return '<span class="badge unknown">UNKNOWN</span>';
    }

    return isTrueValue($value)
        ? '<span class="badge good">' . h($trueLabel) . '</span>'
        : '<span class="badge bad">' . h($falseLabel) . '</span>';
}

/* Retrieve database information */
if (!$token) {

    $error = 'InfluxDB token is not loaded. Start the PHP server using the prepared PowerShell session.';

} else {

    try {

        $currentSql = <<<'SQL'
WITH rooms AS (
 SELECT '1' AS rid, 'Kitchen' AS room, 'esp32-kitchen-01' AS dev
 UNION ALL SELECT '2','Bathroom','esp32-bathroom-01'
 UNION ALL SELECT '3','Bedroom','esp32s3-bedroom-01'
 UNION ALL SELECT '4','Living Room','esp32s3-livingroom-01'
), sessions AS (
 SELECT t.*, r.room, MIN(time) OVER (PARTITION BY t.room_id,t.boot_id) AS first_seen
 FROM smart_home_telemetry t JOIN rooms r ON t.room_id=r.rid AND t.device_id=r.dev
), ranked AS (
 SELECT *, ROW_NUMBER() OVER (
   PARTITION BY room_id ORDER BY first_seen DESC, sample_seq DESC NULLS LAST,
   CASE WHEN sample_seq IS NOT NULL THEN time END ASC, time DESC
 ) AS pos FROM sessions
), current_rooms AS (
 SELECT r.rid,r.room AS label,t.*,time < now() - INTERVAL '10' SECOND AS stale
 FROM rooms r LEFT JOIN ranked t ON t.room_id=r.rid AND t.pos=1
)
SELECT *, CASE WHEN time IS NULL THEN 'No Data' WHEN stale THEN 'Stale Data' WHEN pir_valid IS NOT TRUE OR motion_detected IS NULL THEN 'Sensor Error' WHEN motion_detected THEN 'Motion Detected' ELSE 'No Motion' END AS motion_label
FROM current_rooms ORDER BY rid
SQL;
        foreach (influxQuery($token, $currentSql) as $item) {
            $latestRooms[$item['rid']] = $item['time'] === null ? null : $item;
        }

        // Total database records.
        $databaseCount = influxQuery(
            $token,
            "SELECT COUNT(*) AS total FROM smart_home_telemetry"
        );

        $databaseTotal = (int)(
            $databaseCount[0]['total'] ?? 0
        );

        // Build search conditions.
        $conditions = [];

        if ($selectedRoom !== 'all') {
            $conditions[] = 'room_id = ' . (int)$selectedRoom;
        }

        if ($search !== '') {
            $conditions[] = "device_id LIKE '%" . $search . "%'";
        }

        $where = '';

        if (!empty($conditions)) {
            $where = ' WHERE ' . implode(' AND ', $conditions);
        }

        // Count matching records.
        $countResult = $where === '' ? $databaseCount : influxQuery(
            $token,
            "SELECT COUNT(*) AS total
             FROM smart_home_telemetry" . $where
        );

        $totalRecords = (int)(
            $countResult[0]['total'] ?? 0
        );

        $totalPages = max(
            1,
            (int)ceil($totalRecords / $limit)
        );

        if ($page > $totalPages) {
            $page = $totalPages;
            $offset = ($page - 1) * $limit;
        }

        // Paginated records.
        $records = influxQuery(
            $token,
            "SELECT * FROM smart_home_telemetry"
            . $where
            . " ORDER BY time DESC LIMIT $limit OFFSET $offset"
        );

    } catch (Exception $e) {

        $error = $e->getMessage();

    }
}

$totalPages = max(
    1,
    (int)ceil($totalRecords / $limit)
);

$startRecord = $totalRecords > 0
    ? $offset + 1
    : 0;

$endRecord = min(
    $offset + $limit,
    $totalRecords
);

?>

<!DOCTYPE html>
<html lang="en">

<head>

    <meta charset="UTF-8">

    <meta name="viewport" content="width=device-width, initial-scale=1.0">

    <meta http-equiv="refresh" content="2">

    <title>SmartHome | Database Viewer</title>

    <style>

        * {
            box-sizing: border-box;
        }

        body {
            margin: 0;
            padding: 32px;
            background: #101722;
            color: #e2e8f0;
            font-family: "Segoe UI", Arial, sans-serif;
        }

        .container {
            max-width: 1500px;
            margin: auto;
        }

        h1 {
            color: #f1f5f9;
            font-size: 28px;
            font-weight: 650;
            letter-spacing: -0.7px;
            margin-bottom: 8px;
        }

        .subtitle {
            color: #8997aa;
            font-size: 14px;
            margin-bottom: 32px;
        }

        .section-title {
            color: #dce6f5;
            font-size: 17px;
            font-weight: 600;
            margin: 32px 0 16px;
        }

        .room-grid {
            display: grid;
            grid-template-columns: repeat(4, 1fr);
            gap: 16px;
        }

        .room-card,
        .summary-card,
        .filters,
        .table-container {
            background: #182332;
            border: 1px solid #29384b;
            border-radius: 10px;
        }

        .room-card {
            padding: 21px;
            border-top: 2px solid #527db8;
        }

        .room-card h3 {
            color: #e6edf7;
            font-size: 16px;
            margin: 0 0 7px;
            font-weight: 600;
        }

        .device-name {
            color: #8292a8;
            font-size: 12px;
            margin-bottom: 22px;
            overflow-wrap: anywhere;
        }

        .sensor-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 20px 12px;
        }

        .sensor-label {
            color: #8998ab;
            font-size: 12px;
        }

        .sensor-value {
            color: #dce9fa;
            font-size: 21px;
            font-weight: 600;
            margin-top: 7px;
        }

        .motion {
            font-size: 13px;
            font-weight: 600;
            margin-top: 7px;
        }

        .motion.active {
            color: #75c99b;
        }

        .motion.inactive {
            color: #a0aec0;
        }

        .motion.unavailable {
            color: #e7b66b;
        }

        .room-time {
            color: #77869a;
            font-size: 11px;
            margin-top: 22px;
            overflow-wrap: anywhere;
        }

        .no-data {
            color: #d5b77a;
            font-size: 13px;
            margin-top: 15px;
        }

        .summary-grid {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            gap: 16px;
            margin-top: 20px;
        }

        .summary-card {
            padding: 22px;
        }

        .summary-label {
            color: #8998ab;
            font-size: 13px;
        }

        .summary-card strong {
            display: block;
            color: #dce9fa;
            font-size: 27px;
            font-weight: 600;
            margin-top: 10px;
        }

        .filters {
            display: flex;
            flex-wrap: wrap;
            align-items: end;
            gap: 16px;
            padding: 20px;
            margin-bottom: 20px;
        }

        .filter-group {
            display: flex;
            flex-direction: column;
            gap: 9px;
        }

        label {
            color: #cbd5e1;
            font-size: 13px;
        }

        input,
        select {
            min-width: 190px;
            padding: 11px 13px;
            color: #e2e8f0;
            background: #111c2a;
            border: 1px solid #34445a;
            border-radius: 6px;
            font-size: 13px;
            outline: none;
        }

        input::placeholder {
            color: #718096;
        }

        input:focus,
        select:focus {
            border-color: #638ec5;
            box-shadow: 0 0 0 2px #527db822;
        }

        select option {
            background: #182332;
            color: #e2e8f0;
        }

        button,
        .page-link {
            padding: 11px 17px;
            color: #f1f5f9;
            background: #315783;
            border: 1px solid #426b9c;
            border-radius: 6px;
            cursor: pointer;
            font-size: 13px;
            text-decoration: none;
            transition: background 0.2s ease;
        }

        button:hover,
        .page-link:hover {
            background: #416d9f;
        }

        .clear-link {
            color: #9bacc2;
            text-decoration: none;
            padding: 11px;
            font-size: 13px;
        }

        .clear-link:hover {
            color: #dce9fa;
        }

        .table-container {
            padding: 20px;
            overflow-x: auto;
        }

        table {
            width: 100%;
            border-collapse: collapse;
            font-size: 13px;
            white-space: nowrap;
        }

        th {
            color: #a8b8cc;
            background: #202e40;
            font-weight: 600;
            text-align: left;
            padding: 14px 12px;
            border-bottom: 1px solid #34445a;
        }

        td {
            color: #cbd5e1;
            padding: 14px 12px;
            text-align: left;
            border-bottom: 1px solid #29384b;
        }

        tbody tr:hover {
            background: #202f42;
        }

        .badge,
        .motion-badge {
            display: inline-block;
            padding: 5px 9px;
            border-radius: 5px;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 0.3px;
        }

        .badge.good {
            color: #8bd5a9;
            background: #193b30;
        }

        .badge.bad {
            color: #f0a0a0;
            background: #462b32;
        }

        .badge.unknown {
            color: #a8b3c2;
            background: #303c4c;
        }

        .motion-badge.detected {
            color: #8bd5a9;
            background: #193b30;
        }

        .motion-badge.clear {
            color: #a8b3c2;
            background: #303c4c;
        }

        .error {
            padding: 16px;
            color: #f0a0a0;
            background: #462b32;
            border: 1px solid #71414b;
            border-radius: 8px;
            overflow-wrap: anywhere;
        }

        .pagination {
            display: flex;
            justify-content: space-between;
            align-items: center;
            flex-wrap: wrap;
            gap: 12px;
            margin-top: 22px;
        }

        .pagination-info,
        .footer {
            color: #8292a8;
            font-size: 12px;
        }

        .page-link.disabled {
            color: #8998ab;
            background: #29384b;
            border-color: #34445a;
            pointer-events: none;
        }

        @media (max-width: 1100px) {
            .room-grid {
                grid-template-columns: repeat(2, 1fr);
            }
        }

        @media (max-width: 650px) {

            body {
                padding: 16px;
            }

            .room-grid,
            .summary-grid {
                grid-template-columns: 1fr;
            }

            .filters {
                flex-direction: column;
                align-items: stretch;
            }

            input,
            select {
                width: 100%;
            }

        }

    </style>

</head>

<body>

<div class="container">

    <h1>SmartHome Database Viewer</h1>

    <p class="subtitle">
        Live sensor monitoring and database records from InfluxDB 3 Core
    </p>

    <?php if ($error): ?>

        <div class="error">
            <?= h($error) ?>
        </div>

    <?php else: ?>

        <h2 class="section-title">Live Room Monitoring</h2>

        <div class="room-grid">

            <?php foreach ($roomNames as $roomId => $roomName): ?>

                <?php $room = $latestRooms[$roomId] ?? null; ?>

                <div class="room-card">

                    <h3><?= h($roomName) ?></h3>

                    <?php if ($room): ?>

                        <div class="device-name">
                            <?= h($room['device_id'] ?? null) ?>
                        </div>

                        <div class="sensor-grid">

                            <div>
                                <div class="sensor-label">Temperature</div>

                                <div class="sensor-value">
                                    <?= sensorValue($room, 'temperature_c', 'dht11_valid', '°C') ?>
                                </div>
                            </div>

                            <div>
                                <div class="sensor-label">Humidity</div>

                                <div class="sensor-value">
                                    <?= sensorValue($room, 'humidity_percent', 'dht11_valid', '%') ?>
                                </div>
                            </div>

                            <div>
                                <div class="sensor-label">Light Level</div>

                                <div class="sensor-value">
                                    <?= sensorValue($room, 'light_percent', 'ldr_valid', '%') ?>
                                </div>
                            </div>

                            <div>
                                <div class="sensor-label">Motion</div>

                                <?php $label = $room['motion_label']; ?>
                                <div class="motion <?= $label === 'Motion Detected' ? 'active' :
                                    ($label === 'No Motion' ? 'inactive' : 'unavailable') ?>">
                                    <?= h($label) ?>
                                </div>
                            </div>

                        </div>

                        <div class="room-time">
                            Last received:
                            <?= h(formatPhilippineTime($room['time'] ?? null)) ?>
                        </div>

                    <?php else: ?>

                        <div class="no-data">
                            No Data
                        </div>

                    <?php endif; ?>

                </div>

            <?php endforeach; ?>

        </div>

        <h2 class="section-title">Database Overview</h2>

        <div class="summary-grid">

            <div class="summary-card">

                <span class="summary-label">
                    Total Database Records
                </span>

                <strong>
                    <?= number_format($databaseTotal) ?>
                </strong>

            </div>

            <div class="summary-card">

                <span class="summary-label">
                    Matching Records
                </span>

                <strong>
                    <?= number_format($totalRecords) ?>
                </strong>

            </div>

            <div class="summary-card">

                <span class="summary-label">
                    Current Page
                </span>

                <strong>
                    <?= $page ?> / <?= $totalPages ?>
                </strong>

            </div>

        </div>

    <?php endif; ?>

    <h2 class="section-title">Sensor Database Records</h2>

    <form method="GET" class="filters">

        <div class="filter-group">

            <label for="room">
                <strong>Filter by Room</strong>
            </label>

            <select name="room" id="room">

                <option value="all" <?= $selectedRoom === 'all' ? 'selected' : '' ?>>
                    All Rooms
                </option>

                <option value="1" <?= $selectedRoom === '1' ? 'selected' : '' ?>>
                    Kitchen
                </option>

                <option value="2" <?= $selectedRoom === '2' ? 'selected' : '' ?>>
                    Bathroom
                </option>

                <option value="3" <?= $selectedRoom === '3' ? 'selected' : '' ?>>
                    Bedroom
                </option>

                <option value="4" <?= $selectedRoom === '4' ? 'selected' : '' ?>>
                    Living Room
                </option>

            </select>

        </div>

        <div class="filter-group">

            <label for="search">
                <strong>Search Device ID</strong>
            </label>

            <input
                type="text"
                name="search"
                id="search"
                placeholder="e.g. esp32-kitchen-01"
                value="<?= h($search) ?>"
            >

        </div>

        <input type="hidden" name="page" value="1">

        <button type="submit">
            Search / Filter
        </button>

        <a href="index.php" class="clear-link">
            Clear Filters
        </a>

    </form>

    <?php if (!$error): ?>

        <?php if (empty($records)): ?>

            <div class="table-container">
                No matching records found.
            </div>

        <?php else: ?>

            <div class="table-container">

                <p style="color:#75c99b;font-weight:bold;">
                    ● Connected to InfluxDB
                </p>

                <p class="footer">
                    Showing <?= $startRecord ?>–<?= $endRecord ?>
                    of <?= number_format($totalRecords) ?> matching records
                </p>

                <table>

                    <thead>

                        <tr>
                            <th>Time (PHT)</th>
                            <th>Room</th>
                            <th>Device ID</th>
                            <th>Temperature (°C)</th>
                            <th>Humidity (%)</th>
                            <th>Motion</th>
                            <th>Light (%)</th>
                            <th>DHT11 Status</th>
                            <th>PIR Status</th>
                            <th>LDR Status</th>
                        </tr>

                    </thead>

                    <tbody>

                        <?php foreach ($records as $row): ?>

                            <tr>

                                <td>
                                    <?= h(formatPhilippineTime($row['time'] ?? null)) ?>
                                </td>

                                <td>
                                    <?= h(
                                        $roomNames[(string)($row['room_id'] ?? '')]
                                        ?? ($row['room_id'] ?? null)
                                    ) ?>
                                </td>

                                <td>
                                    <?= h($row['device_id'] ?? null) ?>
                                </td>

                                <td>
                                    <?= sensorValue($row, 'temperature_c', 'dht11_valid', '') ?>
                                </td>

                                <td>
                                    <?= sensorValue($row, 'humidity_percent', 'dht11_valid', '') ?>
                                </td>

                                <td>

                                    <?php
                                        $motion = $row['motion_detected'] ?? null;
                                        $pirValid = $row['pir_valid'] ?? null;
                                    ?>

                                    <?php if ($pirValid === null || !isTrueValue($pirValid) || $motion === null): ?>

                                        <span class="badge unknown">
                                            UNKNOWN
                                        </span>

                                    <?php elseif (isTrueValue($motion)): ?>

                                        <span class="motion-badge detected">
                                            DETECTED
                                        </span>

                                    <?php else: ?>

                                        <span class="motion-badge clear">
                                            NO MOTION
                                        </span>

                                    <?php endif; ?>

                                </td>

                                <td>
                                    <?= sensorValue($row, 'light_percent', 'ldr_valid', '') ?>
                                </td>

                                <td>
                                    <?= statusBadge($row['dht11_valid'] ?? null) ?>
                                </td>

                                <td>
                                    <?= statusBadge($row['pir_valid'] ?? null) ?>
                                </td>

                                <td>
                                    <?= statusBadge($row['ldr_valid'] ?? null) ?>
                                </td>

                            </tr>

                        <?php endforeach; ?>

                    </tbody>

                </table>

                <div class="pagination">

                    <div class="pagination-info">
                        Page <?= $page ?> of <?= $totalPages ?>
                    </div>

                    <div style="display:flex; gap:10px;">

                        <a
                            class="page-link <?= $page <= 1 ? 'disabled' : '' ?>"
                            href="<?= h(pageUrl(max(1, $page - 1), $selectedRoom, $search)) ?>"
                        >
                            Previous
                        </a>

                        <a
                            class="page-link <?= $page >= $totalPages ? 'disabled' : '' ?>"
                            href="<?= h(pageUrl(min($totalPages, $page + 1), $selectedRoom, $search)) ?>"
                        >
                            Next
                        </a>

                    </div>

                </div>

            </div>

        <?php endif; ?>

    <?php endif; ?>

    <p class="footer">
        Database: smarthome · 25 records per page ·
        Philippine Time (UTC+8) · Auto-refreshes every 2 seconds.
    </p>

</div>

</body>
</html>

