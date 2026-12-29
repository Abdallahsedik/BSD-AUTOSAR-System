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
| **DEF-008** | 2026-12-29 | `BSD_RadarInput_SWC` | `RIN-FR-07`, `FR-01` | Req. Review (`test_rin_tc02` raw `49`) | High | **Open (Req. Defect)** |
| **DEF-009** | 2026-12-29 | `BSD_Algorithm_SWC` | `ALG-FR-04`, `ALG-FR-05`, `FR-04` | Req. Review (`test_alg_tc01`) | Medium | **Open (Req. Defect)** |
| **DEF-010** | 2026-12-29 | `BSD_Diagnostic_SWC` | `DIA-FR-01..07`, `FR-15` | Req. Review (`test_int_tc01`) | Medium | **Open (Req. Defect)** |
| **DEF-011** | 2026-12-29 | `BSD_Algorithm_SWC` | `ALG-FR-08`, `FR-14` | Req. Review (no lower speed bound) | Low | **Open (Req. Defect)** |
| **DEF-012** | 2026-12-29 | `BSW / PduR` (`PduR.c`, `PduR.h`) | BSW Routing Contract | `PDUR-TC-05..09` (Unity TDD) | High | Closed (Verified) |
| **DEF-013** | 2026-12-29 | `BSW / CanIf` (`CanIf.c`, `CanIf.h`) | BSW CAN Interface | `CANIF-TC-07..10` (Unity TDD) | Medium | Closed (Verified) |
| **DEF-014** | 2026-12-29 | `BSW / Com` (`Com.c`) | BSW COM Packing / Memory | `COM-TC-05..09` (Unity TDD) | Critical | Closed (Verified) |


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

---

## Open Requirement Defects (Static Testing / SRS Review)

> The defects below were found by challenging the v1.0 SRS and current behavior during review—the current code matches the baseline SRS, but the baseline requirements themselves introduce safety, stability, or usability flaws planned for v2.0.

### DEF-008: Near-field valid target (`< 0.50 m`) treated as `RADAR_FAIL` and clears warning
- **Test Level:** Static Testing (SRS Review) / Integration SIL
- **Severity / Status:** High (Safety) · **Open**
- **Description:** Any radar sample with raw distance `< 50` (`< 0.50 m`, e.g., `0.30 m` or `0.49 m`) is rejected as out-of-range in `BSD_RadarInput_SWC`, setting `RADAR_FAIL` and clearing any active warning/alert in `BSD_Algorithm_SWC`. *(Note: earlier README text mistakenly stated `0.30 m`; the actual implemented and tested lower bound in `test_rin_tc02` is `0.50 m` / raw `50`.)*
- **Expected (Proposed v2.0):** Provided sensor status is `OK` and not a CAN timeout (`0xFFFF`), ultra-close valid returns (`< 0.50 m`) should clamp to the closest valid warning distance and keep `BSD_WARNING` / `BSD_ALERT` active rather than suppressing the warning.
- **Planned Fix:** Update `RIN-FR-07` / `RadarInput.slx`, write a failing TDD test first, regenerate C code, and re-verify.

### DEF-009: Missing hysteresis band at `3.0 m` threshold causes warning flicker
- **Test Level:** Static Testing (SRS Review)
- **Severity / Status:** Medium · **Open**
- **Description:** Distance uses a single hard threshold (`< 3.0 m` active, `>= 3.0 m` clear). A noisy target oscillating between `2.99 m` and `3.01 m` toggles `WARNING → CLEAR → WARNING` every 20 ms cycle and resets `BSD_ALERT` back to `BSD_WARNING`.
- **Expected (Proposed v2.0):** Apply asymmetric hysteresis—enter warning at `<= 3.0 m`, exit to `BSD_CLEAR` only at `>= 3.5 m`.
- **Planned Fix:** Update `ALG-FR-04` / `ALG-FR-05` and `Algorithm.slx`, add TDD oscillation test (`2.99 → 3.01 → 3.49 → 3.50`), regenerate C code.

### DEF-010: All 6 diagnostics report `DIAG_EVT_FAILED` on startup before qualification completes
- **Test Level:** Static Testing (SRS Review) / Integration SIL (`test_int_tc01`)
- **Severity / Status:** Medium · **Open**
- **Description:** `BSD_Diagnostic_SWC` uses `DIAG_DEBOUNCE_CNT = 1`, while upstream `RadarInput` and `VehicleSignals` require 3 consecutive valid samples before outputting `OK`. On every key-on, all 6 diagnostic monitors spuriously report `FAILED` for the first 2 cycles (40 ms).
- **Expected (Proposed v2.0):** Gate diagnostics with `NOT_TESTED` / `INIT` state or a debounce window `>= 3` cycles during startup qualification.
- **Planned Fix:** Update `DIA` SRS and `Diagnostic.slx` (plus align production debounce target), add TDD startup test.

### DEF-011: No lower speed threshold—BSD warns at standstill (`0 km/h`)
- **Test Level:** Static Testing (SRS Review)
- **Severity / Status:** Low (UX) · **Open**
- **Description:** `ALG-FR-08` only defines an upper highway suppression limit (`>= 100.0 km/h`). At `Vehicle_Speed = 0 km/h` with a nearby object (`2.0 m`), the system still activates `BSD_WARNING` (nuisance alerts in traffic/parking).
- **Expected (Proposed v2.0):** Define an active speed window (e.g., `10.0 km/h <= Speed < 100.0 km/h`) with documented standstill suppression behavior.
- **Planned Fix:** Update `FR-14` / `ALG-FR-08` and `Algorithm.slx`, add standstill BVA test (`9.99`, `10.0`, `0.0 km/h`).

---

## Closed BSW / Hand-Written C Defects (TDD)

### DEF-012: Missing `NULL`/DLC validation and non-portable `#include` paths in `PduR`
- **Test Level:** Unit Test (Unity-style C harness: `05_Verification/bsw/pdur/test_pdur.c`)
- **Severity / Status:** High · **Closed (Verified)**
- **Description (TDD Red — 5/9 failed):** `PduR_CanIfRxIndication` forwarded `NULL` `Data` pointers and `DLC > 8` straight to `Com_RxIndication`. `PduR_ComTransmit` forwarded `NULL` `PduInfoPtr`, `NULL` `SduDataPtr`, and `SduLength > 8` to `CanIf_Transmit` (returning `E_OK` instead of `E_NOT_OK`). Additionally, `PduR.c` included `../CanIf/CanIf.h` (folder is lowercase `canif`) and `PduR.h` included `../can/Can_GeneralTypes.h` (folder is `Mcal/Can`), breaking case-sensitive Linux builds.
- **Fix:** Added `PDUR_CAN_MAX_DLC (8U)` with `NULL_PTR` and `DLC <= 8` guards in `PduR.c` and fixed `#include` paths in `PduR.c` / `PduR.h`.
- **Verification (TDD Green):** Re-ran `test_pdur.exe` (**10/10 PASS**) with `gcov -b`: **100.00% line (11/11), 100.00% branch (10/10), 100.00% call (2/2)**.

### DEF-013: Missing `NULL`/DLC guards and non-portable `#include` paths in `CanIf`
- **Test Level:** Unit Test (Unity-style C harness: `05_Verification/bsw/canif/test_canif.c`)
- **Severity / Status:** Medium · **Closed (Verified)**
- **Description (TDD Red — 4/10 failed):** `CanIf_Transmit` forwarded `NULL` `SduDataPtr` and `SduLength > 8` (returning `E_OK`). `CanIf_RxIndication` forwarded `NULL` `Data` and `DLC > 8`. Also `CanIf.c`/`CanIf.h` referenced `../Can/...` instead of `../../Mcal/Can/...`.
- **Fix:** Added `CANIF_CAN_MAX_DLC (8u)`, `NULL_PTR`, and `DLC <= 8` checks in `CanIf.c` and fixed `#include` paths in `CanIf.c` / `CanIf.h`.
- **Verification (TDD Green):** Re-ran `test_canif.exe` (**14/14 PASS**) with `gcov -b`: **100.00% line (39/39), 100.00% branches executed (28/28), 100.00% taken at least once (28/28), 100.00% call (5/5)**.

### DEF-014: Buffer overflow, wrong-direction read, DLC over-read, and missing `NULL` guards in `Com`
- **Test Level:** Unit Test (Unity-style C harness: `05_Verification/bsw/com/test_com.c`)
- **Severity / Status:** Critical (Memory Safety) · **Closed (Verified)**
- **Description (TDD Red — 3/7 failed):** `Com_SendSignal` lacked `cfg->IsTx` and `PduId < COM_NUM_TX_PDUS` checks (passing an RX signal wrote out-of-bounds past `Com_TxIpduBuffer[2][8]`). `Com_ReceiveSignal` lacked `!cfg->IsTx` check. `Com_RxIndication` ignored `DLC` (`(void)DLC;`) and unconditionally copied 8 bytes (reading past shorter 1–2 byte buffers and overwriting adjacent signals). All three functions lacked `NULL_PTR` checks.
- **Fix:** Added `COM_CAN_MAX_DLC (8u)`, `Com_RxPduMinDlc[]`, `NULL_PTR`, direction (`IsTx`), PDU-bounds, and `min <= DLC <= 8` guards in `Com.c`. Invalid frames (`NULL`, truncated, or `DLC > 8`) now invalidate `Com_RxIpduValid[RxPduId]` and clear the RX buffer so `Com_ReceiveSignal` returns `E_NOT_OK` instead of stale data. Added `Com_MainFunctionRx()` (`COM_RX_TIMEOUT_CYCLES = 5`) for cyclic RX deadline monitoring.
- **Verification (TDD Green):** Re-ran `test_com.exe` (**15/15 PASS**, including `COM-TC-09`, `COM-TC-13`..`COM-TC-15`) with `gcov -b`: **92.98% line (53/57), 95.45% branches executed (42/44), 84.09% taken at least once (37/44), 100.00% call (1/1)**.