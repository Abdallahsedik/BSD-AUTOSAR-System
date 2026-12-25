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
| **DEF-004** | 2026-12-25 | `BSD_Warning_SWC` / `bsd.sldd` | `WRN-FR-03`, `WRN-FR-05` | `test_wrn_tc03`, `test_wrn_tc04` | High | Closed (Verified) |
| **DEF-005** | 2026-12-25 | `BSD_Algorithm_SWC` | `ALG-FR-08` | `test_alg_tc06_highway_suppression_at_100kmh` | Medium | Closed (Verified) |
| **DEF-006** | 2026-12-25 | `BSD_Algorithm_SWC` | `ALG-FR-03`, `ALG-FR-04`, `ALG-FR-05` | `test_alg_tc01`, `test_alg_tc02`, `test_alg_tc08` | High | Closed (Verified) |
| **DEF-007** | 2026-12-25 | `BSD_Algorithm_SWC` | `ALG-FR-06`, `ALG-FR-07`, `ALG-FR-12` | `test_alg_tc03`, `test_alg_tc04`, `test_alg_tc05`, `test_alg_tc09` | Critical | Closed (Verified) |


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

### DEF-004: LEDs turn OFF during `BSD_ALERT` state
- **Test Level:** SIL (`pytest` + `gcc`)
- **Description:** When `BSD_State_Left` or `BSD_State_Right` is `BSD_ALERT` (`2`), `LED_Left` / `LED_Right` outputs `LED_OFF` (`0`) instead of `LED_ON` (`1`).
- **Expected:** LEDs must be `LED_ON` for both `BSD_WARNING` and `BSD_ALERT` (`WRN-FR-03`, `WRN-FR-05`).
- **Root Cause:** Although `Warning.slx` (`Led_Left` and `Led_Right`) checked `(State == BSD_WARNING) || (State == BSD_ALERT)`, the `BSDState_T` enum inside `bsd.sldd` defined `BSD_ALERT` as `1` (duplicate of `BSD_WARNING`), shadowing `BSDState_T.m`. Simulink's code generator folded `(x == 1) || (x == 1)` into `if (x == BSD_WARNING)`.
- **Fix:** Updated `BSDState_T.BSD_ALERT` to `2` in `bsd.sldd` (and cleared cached classes), rebuilt `Warning.c`, copied to `04_STM32_Application/App_layer/warning_swc/`, and re-ran `test_wrn_sil.py` (4/4 PASS).

### DEF-005: Highway suppression uses `>` instead of `>=` at `100.0 km/h`
- **Test Level:** SIL (`pytest` + `gcc`)
- **Description:** At `Vehicle_Speed = 100.0 km/h`, `Algorithm` does not force `BSD_CLEAR`.
- **Expected:** `Vehicle_Speed >= 100.0 km/h` must suppress both sides to `BSD_CLEAR` (`ALG-FR-08`).
- **Root Cause:** Suppression comparison block in `Algorithm.slx` uses `> 100.0` instead of `>= 100.0`.
- **Fix:** Change comparison to `>= VSPD_SUPPRESSION_THRESHOLD` (`100.0`), rebuild `Algorithm.c`, and re-run `test_alg_sil.py`.

### DEF-006: Radar distance and status checks missing/bypassed in `Algorithm.c`
- **Test Level:** SIL (`pytest` + `gcc`)
- **Description:** When not speed-suppressed, both `BSD_State_Left` and `BSD_State_Right` unconditionally output `BSD_WARNING` regardless of radar distance (`3.0 m`, `3.5 m`, `5.0 m`) or radar status (`RADAR_FAIL`).
- **Expected:** Each side must independently enter `BSD_WARNING` only when `Radar_Status == RADAR_OK` AND `Distance < 3.0 m`; otherwise `BSD_CLEAR` (`ALG-FR-02..05`).
- **Root Cause:** In `Algorithm.slx` (`Left`/`Right` subsystems), the `Sw_B_In_zone_*` switch branch was constant-folded to `BSD_WARNING` in the generated code (`02_Matlab/Algorithm_autosar_rtw/Algorithm.c`).
- **Fix:** Verify `In_zone_L`/`In_zone_R` wiring and `Sw_B_In_zone_L`/`Sw_B_In_zone_R` switch inputs in `Algorithm.slx` (`Distance < 3.0` AND `Status == RADAR_OK` → `BSD_WARNING`, else `BSD_CLEAR`).

### DEF-007: `BSD_ALERT` transition and `TurnSignal` / `TurnSignal_Status` handling missing
- **Test Level:** SIL (`pytest` + `gcc`)
- **Description:** `Algorithm.c` never reads `TurnSignal` or `TurnSignal_Status` and can never enter or exit `BSD_ALERT`.
- **Expected:** From `BSD_WARNING`, when `TurnSignal_Status == SIGNAL_OK` and same-side turn signal is active (`TURN_LEFT` / `TURN_RIGHT`), state must transition to `BSD_ALERT`; if deactivated or `SIGNAL_FAIL`, return to `BSD_WARNING` (`ALG-FR-06`, `ALG-FR-07`, `ALG-FR-12`).
- **Root Cause:** `TurnSignal` and `TurnSignal_Status` logic is not implemented/wired in `Algorithm.slx` (and `BSDState_T.BSD_ALERT` was previously `1` in `bsd.sldd`).
- **Fix:** Add `TurnSignal` / `TurnSignal_Status` gating in `Left` and `Right` subsystems of `Algorithm.slx`, rebuild `Algorithm.c`, and re-run `test_alg_sil.py`.