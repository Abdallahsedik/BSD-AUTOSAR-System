# 1_PRJ-002 / SWC-01: BSD_VehicleSignals_SWC

|  |  |
| --- | --- |
| **Document ID** | SRS-PRJ-002-VSG |
| **Version** | 1.1 |
| **Date** | 2026-12-25 |
| **Status** | Baseline |
| **Classification** | Personal Portfolio Project |
| **Author** | Abdallah Mohamed Sedik |
| **Parent Document** | SRS-PRJ-002 (Blind Spot Detection) |

---

## 1. Introduction

### 1.1 Purpose

This document specifies the software requirements for the **BSD_VehicleSignals_SWC**. The SWC receives raw vehicle speed, turn signal, gear, and steering angle data, validates it, converts it to engineering units and enumerated types, and publishes each signal with a `SignalStatus_T` validity status to `BSD_Algorithm_SWC` and `BSD_Diagnostic_SWC`.

### 1.2 Scope

`BSD_VehicleSignals_SWC` is responsible for:

- Reading `Vehicle_Speed_Raw` (CAN `0x100`), `Raw_turn_sig` (CAN `0x3A0`), `Gear_Raw` (CAN `0x1A0`), and `Raw_steering` (CAN `0x2E0`)
- Validating each signal (range check, undefined code check, timeout indication)
- Scaling speed and steering angle to engineering units
- Decoding turn signal and gear to enumeration types
- Publishing each value with a `SignalStatus_T` status

Out of scope:
- Highway-speed suppression logic (`BSD_Algorithm_SWC`)
- The `BSD_CLEAR` / `BSD_WARNING` / `BSD_ALERT` state machine (`BSD_Algorithm_SWC`)
- DTC reporting (`BSD_Diagnostic_SWC`)
- CAN reception and signal unpacking (`Can` / `CanIf` / `PduR` / `Com`)

### 1.3 Definitions, Acronyms, and Abbreviations

| Term | Definition |
| --- | --- |
| BSD | Blind Spot Detection |
| SWC | Software Component |
| RTE | Runtime Environment |
| Com | AUTOSAR Communication module (signal packing/unpacking, Rx timeout) |
| Runnable | Schedulable entry point of an SWC |
| `SignalStatus_T` | Enumeration describing the validity of a vehicle signal (`SIGNAL_OK` / `SIGNAL_FAIL`) |
| `TurnSignal_T` | Enumeration describing the turn signal state |
| `Gear_T` | Enumeration describing the gear state |

### 1.4 References

- SRS-PRJ-002: Software Requirements Specification, Blind Spot Detection (BSD)
- AUTOSAR Classic Platform: Software Component Template Specifications
- MISRA C:2012 Guidelines

---

## 2. SWC Overview

### 2.1 Position in the Architecture

```
  ABS (0x100) ──┐
  BCM (0x3A0) ──┤     ┌──────────┐     ┌───────────────────────────┐     ┌────────────────────┐
  TCU (0x1A0) ──┼────▶│ Com (Rx) │────▶│  BSD_VehicleSignals_SWC   │──┬─▶│  BSD_Algorithm_SWC │
  EPS (0x2E0) ──┘     └──────────┘     │                           │  │  └────────────────────┘
                                       │  validate → scale/decode  │  │  ┌────────────────────┐
                                       │  → publish status         │  └─▶│  BSD_Diagnostic_SWC│
                                       └───────────────────────────┘     └────────────────────┘
```

### 2.2 Interfaces Summary

| Direction | Interface | Data Element | Type |
| --- | --- | --- | --- |
| Input | `SRI_SpeedRaw` | `Vehicle_Speed_Raw` | `uint16` |
| Input | `SRI_TurnSignalRaw` | `Raw_turn_sig` | `uint8` |
| Input | `SRI_GearRaw` | `Gear_Raw` | `uint8` |
| Input | `SRI_SteeringRaw` | `Raw_steering` | `sint16` |
| Output | `SRI_VehicleData` | `Vehicle_Speed`, `Speed_Status` | `float32`, `SignalStatus_T` |
| Output | `SRI_VehicleData` | `TurnSignal`, `TurnSignal_Status` | `TurnSignal_T`, `SignalStatus_T` |
| Output | `SRI_VehicleData` | `Gear`, `Gear_Status` | `Gear_T`, `SignalStatus_T` |
| Output | `SRI_VehicleData` | `Steering_Angle`, `Steering_Status` | `float32`, `SignalStatus_T` |

### 2.3 Runnable

| Runnable (Generated C Symbol) | Trigger | Period |
| --- | --- | --- |
| `VehicleSignals_Step` (`RE_VehicleSignals_Run`) | Timing event | 20 ms |

---

## 3. Data Types

### 3.1 Raw Types

| Signal | CAN ID | DLC | Type |
| --- | --- | --- | --- |
| `Vehicle_Speed_Raw` | `0x100` | 2 | `uint16` |
| `Raw_turn_sig` | `0x3A0` | 1 | `uint8` |
| `Gear_Raw` | `0x1A0` | 1 | `uint8` |
| `Raw_steering` | `0x2E0` | 2 | `sint16` |

### 3.2 Output Types

| Signal | Type | Unit |
| --- | --- | --- |
| `Vehicle_Speed` | `float32` | km/h |
| `Steering_Angle` | `float32` | degree |
| `TurnSignal` | `TurnSignal_T` | — |
| `Gear` | `Gear_T` | — |
| `*_Status` | `SignalStatus_T` | — |

### 3.3 Enumerations

All enumerations use `uint8` as the underlying type. Boolean types shall not be used.

**`SignalStatus_T`**

| Enumerator | Value | Meaning |
| --- | --- | --- |
| `SIGNAL_OK` | 0 | Signal is valid and can be used by consumers |
| `SIGNAL_FAIL` | 1 | Signal is invalid, undefined, or missing and shall not be used |

**`TurnSignal_T`**

| Enumerator | Value | Meaning |
| --- | --- | --- |
| `TURN_OFF` | 0 | No turn signal active |
| `TURN_LEFT` | 1 | Left turn signal active |
| `TURN_RIGHT` | 2 | Right turn signal active |

**`Gear_T`**

| Enumerator | Value | Meaning |
| --- | --- | --- |
| `GEAR_PARK` | 0 | Park |
| `GEAR_REVERSE` | 1 | Reverse |
| `GEAR_NEUTRAL` | 2 | Neutral |
| `GEAR_DRIVE` | 3 | Drive |

---

## 4. Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| VSG-FR-01 | The SWC shall read `Vehicle_Speed_Raw` (CAN `0x100`) every execution cycle | High |
| VSG-FR-02 | The SWC shall read `Raw_turn_sig` (CAN `0x3A0`) every execution cycle | High |
| VSG-FR-03 | The SWC shall read `Gear_Raw` (CAN `0x1A0`) every execution cycle | Medium |
| VSG-FR-04 | The SWC shall read `Raw_steering` (CAN `0x2E0`) every execution cycle | Medium |
| VSG-FR-05 | The SWC shall process the four signals independently; a failure of one signal shall not change the status of another | High |
| VSG-FR-06 | The SWC shall convert speed using `Vehicle_Speed = Vehicle_Speed_Raw × VSPD_RESOLUTION_KMH` when `Speed_Status == SIGNAL_OK` | High |
| VSG-FR-07 | The SWC shall set `Speed_Status` to `SIGNAL_FAIL` when `Vehicle_Speed_Raw` is outside the inclusive range `[VSPD_RAW_MIN, VSPD_RAW_MAX]` (`0 <= raw <= 30000` is valid; `0` is valid) | High |
| VSG-FR-08 | The SWC shall convert steering angle using `Steering_Angle = Raw_steering × STEER_RESOLUTION_DEG` when `Steering_Status == SIGNAL_OK` | Medium |
| VSG-FR-09 | The SWC shall set `Steering_Status` to `SIGNAL_FAIL` when `Raw_steering` is outside `[STEER_RAW_MIN, STEER_RAW_MAX]` (`[-9000, 9000]` inclusive) | Medium |
| VSG-FR-10 | The SWC shall decode `Raw_turn_sig` to `TurnSignal_T` according to Section 5.2 | Critical |
| VSG-FR-11 | The SWC shall set `TurnSignal_Status` to `SIGNAL_FAIL` when `Raw_turn_sig` holds an undefined code (`> 2`) | Critical |
| VSG-FR-12 | The SWC shall decode `Gear_Raw` to `Gear_T` according to Section 5.2 | Medium |
| VSG-FR-13 | The SWC shall set `Gear_Status` to `SIGNAL_FAIL` when `Gear_Raw` holds an undefined code (`> 3`) | Medium |
| VSG-FR-14 | When a signal status is `SIGNAL_FAIL` (including during startup/recovery cycles before `VSG_RECOVERY_CNT` is reached), the SWC shall output the configured fail-safe value instead of a scaled or decoded value | High |
| VSG-FR-15 | A frame timeout indicated by `Com` via its configured invalid replacement value shall be treated as `SIGNAL_FAIL` | High |
| VSG-FR-16 | The SWC shall initialize all four signal statuses to `SIGNAL_FAIL` at startup and keep them `SIGNAL_FAIL` until `VSG_RECOVERY_CNT` consecutive valid samples are received | High |
| VSG-FR-17 | Any invalid sample during recovery shall reset that signal's recovery counter to `0` | Medium |
| VSG-FR-18 | The SWC shall write all elements of `SRI_VehicleData` in the same execution cycle | High |
| VSG-FR-19 | The SWC shall execute every 20 ms | High |
| VSG-FR-20 | The SWC shall not use boolean types for any status signal; all validity information shall be exchanged as `SignalStatus_T` | High |

---

## 5. Validation and Decoding Logic

### 5.1 Per-Signal Validation Rules

| Signal | Failure Conditions | Fail-Safe Output |
| --- | --- | --- |
| Speed | `Vehicle_Speed_Raw < VSPD_RAW_MIN` or `> VSPD_RAW_MAX` | `VSPD_FAILSAFE_KMH` (`0.0`) |
| Turn signal | `Raw_turn_sig > 2` (undefined code / timeout value) | `TURN_OFF` (`0`) |
| Gear | `Gear_Raw > 3` (undefined code / timeout value) | `GEAR_FAILSAFE` (`GEAR_PARK`) |
| Steering | `Raw_steering < STEER_RAW_MIN` or `> STEER_RAW_MAX` | `STEER_FAILSAFE_DEG` (`0.0`) |

A signal status is `SIGNAL_OK` only when its recovery counter reaches `VSG_RECOVERY_CNT` (`3`) consecutive valid samples.

### 5.2 Decoding Tables

| `Raw_turn_sig` | `TurnSignal_T` |
| --- | --- |
| `0` | `TURN_OFF` |
| `1` | `TURN_LEFT` |
| `2` | `TURN_RIGHT` |
| `> 2` | `TURN_OFF` (Status = `SIGNAL_FAIL`) |

| `Gear_Raw` | `Gear_T` |
| --- | --- |
| `0` | `GEAR_PARK` |
| `1` | `GEAR_REVERSE` |
| `2` | `GEAR_NEUTRAL` |
| `3` | `GEAR_DRIVE` |
| `> 3` | `GEAR_PARK` (Status = `SIGNAL_FAIL`) |

### 5.3 Status Transitions (per signal)

| Current Status | Condition | Next Status |
| --- | --- | --- |
| `SIGNAL_FAIL` (init or faulted) | `VSG_RECOVERY_CNT` (3) consecutive valid samples | `SIGNAL_OK` |
| `SIGNAL_OK` | Any failure condition becomes active (counter resets to 0) | `SIGNAL_FAIL` |
| `SIGNAL_FAIL` | Fewer than 3 consecutive valid samples or failure active | `SIGNAL_FAIL` |

### 5.4 Configuration Parameters

| Parameter | Description | Value |
| --- | --- | --- |
| `VSPD_RESOLUTION_KMH` | km/h per raw count | `0.01` |
| `VSPD_RAW_MIN` | Minimum valid raw speed (inclusive) | `0` |
| `VSPD_RAW_MAX` | Maximum valid raw speed (inclusive) | `30000` |
| `VSPD_FAILSAFE_KMH` | Speed output while `SIGNAL_FAIL` | `0.0` |
| `STEER_RESOLUTION_DEG` | Degrees per raw count | `0.1` |
| `STEER_RAW_MIN` | Minimum valid raw steering (inclusive) | `-9000` |
| `STEER_RAW_MAX` | Maximum valid raw steering (inclusive) | `9000` |
| `STEER_FAILSAFE_DEG` | Steering output while `SIGNAL_FAIL` | `0.0` |
| `GEAR_FAILSAFE` | Gear output while `SIGNAL_FAIL` | `GEAR_PARK` (`0`) |
| `VSG_RECOVERY_CNT` | Consecutive valid samples needed to transition to `SIGNAL_OK` | `3` |

---

## 6. Non-Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| VSG-NFR-01 | The SWC shall not use dynamic memory allocation | High |
| VSG-NFR-02 | The SWC code shall comply with MISRA C:2012 | High |
| VSG-NFR-03 | The SWC shall be deterministic: the same inputs and internal state shall produce the same outputs | High |
| VSG-NFR-04 | Execution time per cycle shall be bounded (parent NFR-01) | High |
| VSG-NFR-05 | Shared data written by the SWC shall be protected against race conditions (parent NFR-04) | High |
| VSG-NFR-06 | The SWC shall hold only recovery counters per signal | Medium |

---

## 7. Port Specification

| Port | Type | Interface | Access Mode |
| --- | --- | --- | --- |
| `RPort_Vehicle_Speed_Raw` | Receiver | `SRI_SpeedRaw` | Implicit receive |
| `RPort_TurnSignal_Raw` | Receiver | `SRI_TurnSignalRaw` | Implicit receive |
| `RPort_Gear_Raw` | Receiver | `SRI_GearRaw` | Implicit receive |
| `RPort_Steering_Raw`
| `RPort_Steering_Raw` | Receiver | `SRI_SteeringRaw` | Implicit receive |
| `PPort_VehicleData` | Sender | `SRI_VehicleData` | Implicit send |
---


## 8. Traceability Matrix

| SWC Requirement | Parent Requirement | Verification Method |
| --- | --- | --- |
| VSG-FR-01, VSG-FR-02, VSG-FR-03, VSG-FR-04, VSG-FR-18 | FR-01, FR-03 | MIL, SIL |
| VSG-FR-05 | FR-15 | SIL (Fault Injection) |
| VSG-FR-06, VSG-FR-07 | FR-04, FR-14 | MIL, SIL (3-Value BVA) |
| VSG-FR-08, VSG-FR-09 | FR-01 | MIL, SIL (3-Value BVA) |
| VSG-FR-10, VSG-FR-11 | FR-03, FR-15 | MIL, SIL (EP / Negative) |
| VSG-FR-12, VSG-FR-13 | FR-01, FR-15 | MIL, SIL (EP / Negative) |
| VSG-FR-14, VSG-FR-15 | FR-15 | SIL (Fault Injection) |
| VSG-FR-16, VSG-FR-17 | FR-15 | SIL (State Transition) |
| VSG-FR-19, VSG-FR-20, VSG-NFR-01..06 | FR-11, NFR-01, NFR-04 | `cppcheck` / Code Review |

---
## 9. Verification Plan

| Test ID | ISTQB Technique | Scenario | Expected Result | Traceability |
| --- | --- | --- | --- | --- |
| VSG-TC-01 | 3-Value BVA | `Vehicle_Speed_Raw` = `0`, `1`, `29999`, `30000`, `30001` | `0..30000` → `SIGNAL_OK` (`0.0`, `0.01`, `299.99`, `300.0 km/h`) after 3 cycles; `30001` → `SIGNAL_FAIL` (`0.0 km/h`) | VSG-FR-06, VSG-FR-07, VSG-FR-14 |
| VSG-TC-02 | 3-Value BVA | `Raw_steering` = `-9001`, `-9000`, `-8999`, `8999`, `9000`, `9001` | `-9000..9000` → `SIGNAL_OK` (`-900.0`, `-899.9`, `899.9`, `900.0 deg`) after 3 cycles; `-9001`, `9001` → `SIGNAL_FAIL` (`0.0 deg`) | VSG-FR-08, VSG-FR-09, VSG-FR-14 |
| VSG-TC-03 | Equivalence Partitioning | `Raw_turn_sig` = `0`, `1`, `2` (3 consecutive cycles) | `SIGNAL_OK` with `TURN_OFF`, `TURN_LEFT`, `TURN_RIGHT` | VSG-FR-10 |
| VSG-TC-04 | Negative / Fault Injection | `Raw_turn_sig` = `3` (undefined) & `0xFF` (timeout) after valid startup | `SIGNAL_FAIL` with fail-safe output `TURN_OFF` | VSG-FR-11, VSG-FR-14, VSG-FR-15 |
| VSG-TC-05 | Equivalence Partitioning | `Gear_Raw` = `0`, `1`, `2`, `3` (3 consecutive cycles) | `SIGNAL_OK` with `GEAR_PARK`, `GEAR_REVERSE`, `GEAR_NEUTRAL`, `GEAR_DRIVE` | VSG-FR-12 |
| VSG-TC-06 | Negative / Fault Injection | `Gear_Raw` = `4` (undefined) & `0xFF` (timeout) after valid startup | `SIGNAL_FAIL` with fail-safe output `GEAR_PARK` | VSG-FR-13, VSG-FR-14, VSG-FR-15 |
| VSG-TC-07 | Fault Injection | `Vehicle_Speed_Raw` = `0xFFFF` (`65535`, timeout) after valid startup | `SIGNAL_FAIL` with fail-safe output `0.0 km/h` | VSG-FR-07, VSG-FR-14, VSG-FR-15 |
| VSG-TC-08 | State Transition (Startup) | Valid inputs for startup cycles 1 and 2 (`< VSG_RECOVERY_CNT`) | All 4 statuses remain `SIGNAL_FAIL` with fail-safe outputs | VSG-FR-14, VSG-FR-16 |
| VSG-TC-09 | State Transition (Reset) | 2 valid speed samples → 1 invalid (`40000`) → 3 valid samples | Remains `SIGNAL_FAIL` on cycle 5; becomes `SIGNAL_OK` on cycle 6 | VSG-FR-16, VSG-FR-17 |
| VSG-TC-10 | Fault Injection | After valid startup, inject `Vehicle_Speed_Raw = 40000` | `Speed_Status = SIGNAL_FAIL`; steering, turn signal, and gear stay `SIGNAL_OK` | VSG-FR-05 |
---

## 10. Revision History

| Version | Date | Author | Description |
| --- | --- | --- | --- |
| 1.0 | 2026-10-07 | Abdallah Mohamed Sedik | Initial release |
| 1.1 | 2026-12-25 | Abdallah Mohamed Sedik | Baseline alignment with generated C code and recovery counter |
| 1.2 | 2026-12-28 | Abdallah Mohamed Sedik | Completed Traceability Matrix and Verification Plan with 3-value BVA, Com timeout values (`0xFF`, `0xFFFF`), and ISTQB techniques (`VSG-TC-01`..`VSG-TC-10`) |