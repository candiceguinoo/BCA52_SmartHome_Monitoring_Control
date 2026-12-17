# Static Analysis Report - Living Room

## Environment
- PlatformIO environment: `livingroom`
- Board: `esp32-s3-devkitc-1`
- Analysis tool: Cppcheck through PlatformIO `pio check`

## Results

| Severity | Findings |
|---|---:|
| High | 0 |
| Medium | 0 |
| Low | 36 |
| **Total** | **36** |

**Status:** PASSED

**Analysis duration:** 00:01:25.875

## Findings

All remaining findings are low-severity style suggestions.

Common findings across the environments include:
- Functions reported as unused by the static analyzer.
- Variable-scope suggestions.
- Const-related suggestions.

The Living Room environment additionally reports unused structure-member suggestions in the HTTP client task.

These findings were retained for review because some functions and members may be used through ESP-IDF application entry points, runtime task execution, or configuration-specific code paths.

## Verification

The following changes were checked:
- Initialization of `pending_item` in `mqtt_task.c`.
- Certificate length calculation using `uintptr_t` in `mqtt_manager.c`.

The previous uninitialized-variable and pointer-subtraction findings no longer appear in the final analysis output.

## Conclusion

The Living Room environment passed static analysis with zero high-severity and zero medium-severity findings.
