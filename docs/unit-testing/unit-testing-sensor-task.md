# Sensor Task Unit Testing

## Objective
Validate the Sensor Task initialization, sensor fault handling, FreeRTOS queue management, and task creation behavior for all four SmartHome room configurations.

## Source Files
- `src/tasks/sensor_task.c`
- `src/tasks/sensor_task.h`
- `test/sensor_task.c`

## Test Environment
- Compiler: GCC
- Language standard: C11
- Compiler flags: `-Wall -Wextra -Wpedantic -Werror`
- Platform: Windows host environment
- FreeRTOS and ESP-IDF dependencies: Host-side stubs

## Test Coverage
- Initial queue unavailable.
- Queue creation failure.
- PIR initialization failure.
- LDR initialization failure.
- Sensor fault readiness reporting.
- FreeRTOS task creation failure.
- Queue cleanup after task creation failure.
- Successful initialization.
- Queue getter returns the created queue.
- Repeated initialization does not create another queue or task.

## Results

| Room | Checks Passed | Result |
|---|---:|---|
| Kitchen | 25 | PASS |
| Bathroom | 25 | PASS |
| Bedroom | 25 | PASS |
| Living Room | 25 | PASS |
| **Total** | **100** | **PASS** |

All four room-specific test executables compiled successfully using strict GCC warning settings.

## Limitations
The tests use host-side stubs to simulate FreeRTOS, ESP-IDF, and sensor manager functions. They do not execute the infinite sensor acquisition loop or verify actual DHT11, PIR, and LDR hardware readings.

## Conclusion
All 100 Sensor Task unit test checks passed across the four room configurations. Queue management, initialization error handling, sensor fault reporting, and task creation behavior passed.
