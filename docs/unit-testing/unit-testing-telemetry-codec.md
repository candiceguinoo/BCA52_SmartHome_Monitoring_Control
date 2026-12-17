# Unit Testing Report: Telemetry Codec

**Test file:** test/telemetry_codec.c
**Implementation:** src/http/telemetry_codec.c
**JSON library:** ESP-IDF managed cJSON 1.7.19~2
**Compiler:** GCC (MinGW)
**Compilation standard:** C11
**Compiler flags:** -Wall -Wextra -Wpedantic -Werror

## Test coverage

- Expected device IDs for all four rooms
- Invalid room ID
- Valid and invalid device identity
- Null reading pointer
- Gateway token configuration for each room
- Valid JSON encoding
- JSON decoding and round-trip field checks
- Null encoding arguments
- Insufficient output buffer
- Invalid temperature, humidity, light, and timestamp
- Invalid PIR state
- Null and empty decoding input
- Malformed JSON
- Trailing data after JSON
- Incorrect device identity during decoding

## Four-room test results

| Environment | ROOM_ID | Checks | Result |
|---|---:|---:|---|
| Kitchen | 1 | 42 | PASS |
| Bathroom | 2 | 42 | PASS |
| Bedroom | 3 | 42 | PASS |
| Living Room | 4 | 42 | PASS |

**Total checks:** 168
**Passed:** 168
**Failed:** 0
**Compilation:** Successful for all four configurations

## Conclusion

The Telemetry Codec passed all 42 assertions under each of the
four room-specific compile-time configurations.

The tests used the project's actual telemetry codec implementation
and bundled cJSON source, with temporary host compatibility headers
and dummy gateway tokens.

This verifies the tested codec logic on the Windows host. ESP-IDF
integration and hardware behavior require separate verification.
