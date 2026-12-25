# Defect Log — BSD AUTOSAR ECU

**Project:** 00_PRJ-002 (Blind Spot Detection)  
**Tester:** Abdallah Mohamed Sedik  

---

## Defect Summary

| Defect ID | Date | SWC / Module | Req ID | Failed Test Case | Severity | Status |
| --- | --- | --- | --- | --- | --- | --- |
| **DEF-001** | 2026-12-25 | `BSD_VehicleSignals_SWC` | `VSG-FR-07` | `test_vsg_tc01_speed_valid_boundaries` | High | Closed (Verified) |
| **DEF-002** | 2026-12-25 | `BSD_VehicleSignals_SWC` | `VSG-FR-09` | `test_vsg_tc07_steering_valid_boundaries` | Medium | Closed (Verified) |
| **DEF-003** | 2026-12-25 | `BSD_VehicleSignals_SWC` | `VSG-FR-14`, `VSG-FR-16` | `test_vsg_tc09_startup_failsafe_until_3_cycles` | High | Closed (Verified) |

---

## Detailed Defect Reports

### DEF-001: Zero vehicle speed (`0`) rejected as `SIGNAL_FAIL`
- **Test Level:** SIL (`pytest` + `gcc`)
- **Description:** When `Vehicle_Speed_Raw = 0` is applied for 3 consecutive cycles, `Speed_Status` returns `SIGNAL_FAIL` (`1`) instead of `SIGNAL_OK` (`0`).
- **Expected:** `0` is within `[0, 30000]` inclusive and must be `SIGNAL_OK`.
- **Root Cause:** Lower-bound block `Is_Speed_Raw_Below_Min` in `VehicleSignals.slx` used strict `>` instead of `>=`.
- **Fix:** Update comparison to `>= VSPD_RAW_MIN` (`0`), regenerate C code, and re-run `test_vsg_sil.py`.

### DEF-002: Minimum steering boundary (`-9000`) rejected as `SIGNAL_FAIL`
- **Test Level:** SIL (`pytest` + `gcc`)
- **Description:** When `Raw_steering = -9000` is applied for 3 consecutive cycles, `Steering_Status` returns `SIGNAL_FAIL` (`1`) instead of `SIGNAL_OK` (`0`).
- **Expected:** `-9000` is within `[-9000, 9000]` inclusive and must be `SIGNAL_OK`.
- **Root Cause:** Lower-bound block `Is_Steering_Below_Min` in `VehicleSignals.slx` used strict `>` instead of `>=`.
- **Fix:** Update comparison to `>= STEER_RAW_MIN` (`-9000`), regenerate C code, and re-run `test_vsg_sil.py`.

### DEF-003: Non-failsafe values output during startup/recovery while status is `SIGNAL_FAIL`
- **Test Level:** SIL (`pytest` + `gcc`)
- **Description:** During cycles 1 and 2 of startup/recovery, `Speed_Status` is `SIGNAL_FAIL` (`1`), but `Vehicle_Speed` outputs the scaled value (e.g., `50.0 km/h`) instead of `VSPD_FAILSAFE_KMH` (`0.0`). Same pattern affects `Steering`, `Gear`, and `TurnSignal`.
- **Expected:** While status is `SIGNAL_FAIL`, all outputs must hold their configured fail-safe values (`VSG-FR-14`).
- **Root Cause:** Output value switches in `VehicleSignals.slx` checked `Counter_Prev != 0` instead of `Counter_Prev >= VSG_RECOVERY_CNT` (`3`).
- **Fix:** Change output value switch conditions to `Counter_Prev >= 3`, regenerate C code, and re-run `test_vsg_sil.py`.