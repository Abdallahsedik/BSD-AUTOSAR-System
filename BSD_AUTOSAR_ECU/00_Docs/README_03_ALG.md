# 3_PRJ-002 / SWC-03: BSD_Algorithm_SWC

**Document ID:** SRS-PRJ-002-ALG
**Version:** 1.1
**Date:** 2026-12-25
**Status:** Baseline
**Classification:** Personal Portfolio Project
**Author:** Abdallah Mohamed Sedik
**Parent Document:** SRS-PRJ-002 (Blind Spot Detection)

---

## 1. Introduction

### 1.1 Purpose

This document specifies the software requirements for the `BSD_Algorithm_SWC`. It evaluates validated radar distances and vehicle states (speed, turn signal) to determine the BSD state (`BSD_CLEAR`, `BSD_WARNING`, `BSD_ALERT`) independently for the left and right sides.

### 1.2 Scope

`BSD_Algorithm_SWC` is responsible for:
- Reading validated `Distance` and `Status` from `BSD_RadarInput_SWC` (Left and Right)
- Reading `Vehicle_Speed`, `Speed_Status`, `TurnSignal`, and `TurnSignal_Status` from `BSD_VehicleSignals_SWC`
- Executing the `BSD_CLEAR` / `BSD_WARNING` / `BSD_ALERT` state machine independently per side
- Applying highway-speed suppression and fail-safe handling
- Publishing `BSD_State_Left` and `BSD_State_Right` to `BSD_Warning_SWC`

Out of scope:
- Raw signal validation and scaling (`BSD_RadarInput_SWC`, `BSD_VehicleSignals_SWC`)
- CAN reception/transmission, LED control, and DTC reporting

### 1.3 Definitions, Acronyms, and Abbreviations

| Term | Definition |
| --- | --- |
| BSD | Blind Spot Detection |
| SWC | Software Component |
| Highway Suppression | Forcing `BSD_CLEAR` when `Vehicle_Speed >= VSPD_SUPPRESSION_THRESHOLD` |
| `BSDState_T` | Enumeration describing the blind spot warning state |

### 1.4 References

- SRS-PRJ-002: Software Requirements Specification, Blind Spot Detection (BSD)
- AUTOSAR Classic Platform: Software Component Template Specifications

---

## 2. SWC Overview

### 2.1 Position in the Architecture

```mermaid
graph LR
    A[BSD_RadarInput_SWC] -->|SRI_RadarData| C(BSD_Algorithm_SWC)
    B[BSD_VehicleSignals_SWC] -->|SRI_VehicleData| C
    C -->|SRI_AlgorithmState| D[BSD_Warning_SWC]
```

### 2.2 Interfaces Summary

| Direction | Interface | Data Element | Type |
| --- | --- | --- | --- |
| Input | `SRI_RadarData` | `Distance` (Left/Right), `Status` (Left/Right) | `float32`, `RadarStatus_T` |
| Input | `SRI_VehicleData` | `Vehicle_Speed`, `Speed_Status` | `float32`, `SignalStatus_T` |
| Input | `SRI_VehicleData` | `TurnSignal`, `TurnSignal_Status` | `TurnSignal_T`, `SignalStatus_T` |
| Output | `SRI_AlgorithmState` | `BSD_State_Left`, `BSD_State_Right` | `BSDState_T` |

### 2.3 Runnable

| Runnable | Trigger | Period |
| --- | --- | --- |
| `RE_Algorithm_Run` | Timing event | 20 ms |

---

## 3. Data Types

### 3.1 `BSDState_T`

Underlying type `uint8`. Boolean types shall not be used.

| Enumerator | Value | Meaning |
| --- | --- | --- |
| `BSD_CLEAR` | 0 | No object in blind spot / suppressed / fail-safe |
| `BSD_WARNING` | 1 | Object in blind spot (`< 3.0 m`), no same-side turn signal |
| `BSD_ALERT` | 2 | Object in blind spot (`< 3.0 m`) AND same-side turn signal active |

---

## 4. Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| ALG-FR-01 | The SWC shall read radar distances, radar statuses, vehicle speed, speed status, turn signal, and turn signal status every cycle | High |
| ALG-FR-02 | The SWC shall process the left and right blind spot zones independently | High |
| ALG-FR-03 | The SWC shall force a side's state to `BSD_CLEAR` if that side's radar `Status == RADAR_FAIL` | High |
| ALG-FR-04 | The SWC shall transition from `BSD_CLEAR` to `BSD_WARNING` when radar is `RADAR_OK`, `Distance < 3.0 m`, speed is `SIGNAL_OK`, and `Vehicle_Speed < 100.0 km/h` | High |
| ALG-FR-05 | The SWC shall transition from `BSD_WARNING` or `BSD_ALERT` to `BSD_CLEAR` when `Distance >= 3.0 m` | High |
| ALG-FR-06 | The SWC shall transition from `BSD_WARNING` to `BSD_ALERT` when `TurnSignal_Status == SIGNAL_OK` AND `TurnSignal` is active on the same side (`TURN_LEFT` for Left, `TURN_RIGHT` for Right) | Critical |
| ALG-FR-07 | The SWC shall transition from `BSD_ALERT` to `BSD_WARNING` when the same-side turn signal is deactivated or `TurnSignal_Status == SIGNAL_FAIL` (while `Distance < 3.0 m` and radar/speed valid) | High |
| ALG-FR-08 | The SWC shall force both sides to `BSD_CLEAR` when `Vehicle_Speed >= VSPD_SUPPRESSION_THRESHOLD` (`100.0 km/h`) | Medium |
| ALG-FR-09 | The SWC shall force both sides to `BSD_CLEAR` when `Speed_Status == SIGNAL_FAIL` (fail-safe) | High |
| ALG-FR-10 | The SWC shall execute every 20 ms | High |
| ALG-FR-11 | The SWC shall not use boolean types; all states shall be `BSDState_T` | High |
| ALG-FR-12 | If `TurnSignal_Status == SIGNAL_FAIL`, the SWC shall treat turn signal as `TURN_OFF` and shall not enter `BSD_ALERT` | High |

---

## 5. Logic and Configuration

### 5.1 State Transition Table (per side)

| Current State | Condition | Next State |
| --- | --- | --- |
| *Any* | `Speed_Status == SIGNAL_FAIL` OR `Vehicle_Speed >= 100.0` OR `Radar_Status == RADAR_FAIL` | `BSD_CLEAR` |
| `BSD_CLEAR` | `Distance < 3.0 m` (with valid radar & `Speed < 100.0`) | `BSD_WARNING` |
| `BSD_WARNING` | Same-side Turn Signal active (`TurnSignal_Status == SIGNAL_OK`) | `BSD_ALERT` |
| `BSD_WARNING` | `Distance >= 3.0 m` | `BSD_CLEAR` |
| `BSD_ALERT` | Same-side Turn Signal inactive OR `TurnSignal_Status == SIGNAL_FAIL` | `BSD_WARNING` |
| `BSD_ALERT` | `Distance >= 3.0 m` | `BSD_CLEAR` |

### 5.2 Configuration Parameters

| Parameter | Description | Value |
| --- | --- | --- |
| `BSD_WARN_DISTANCE_M` | Distance threshold for warning (`< 3.0` active, `>= 3.0` clear) | `3.0` |
| `VSPD_SUPPRESSION_THRESHOLD` | Speed limit (`>=`) to suppress BSD | `100.0` (km/h) |

---

## 6. Non-Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| ALG-NFR-01 | The SWC shall not use dynamic memory allocation | High |
| ALG-NFR-02 | The SWC code shall comply with MISRA C:2012 | High |
| ALG-NFR-03 | Execution jitter shall not exceed ±2 ms | High |

---

## 7. Port Specification

| Port | Type | Interface | Access Mode |
| --- | --- | --- | --- |
| `RPort_RadarData` (Left/Right) | Receiver | `SRI_RadarData` | Implicit receive |
| `RPort_VehicleData` | Receiver | `SRI_VehicleData` | Implicit receive |
| `PPort_AlgorithmState` | Sender | `SRI_AlgorithmState` | Implicit send |

---

## 8. Traceability Matrix

| SWC Requirement | Parent Requirement | Verification Method |
| --- | --- | --- |
| ALG-FR-01, ALG-FR-02 | FR-01 | MIL, SIL |
| ALG-FR-03, ALG-FR-09, ALG-FR-12 | FR-15 | MIL, SIL (Fault Injection) |
| ALG-FR-04, ALG-FR-05 | FR-01, FR-02, FR-04 | MIL, SIL |
| ALG-FR-06, ALG-FR-07 | FR-03 | MIL, SIL |
| ALG-FR-08 | FR-14 | MIL, SIL |
| ALG-FR-10, ALG-FR-11, ALG-NFR-01..02 | FR-11, NFR-01 | `cppcheck` / Code Review |

---

## 9. Verification Plan

| Test ID | ISTQB Technique | Scenario | Expected Result | Traceability |
| --- | --- | --- | --- | --- |
| ALG-TC-01 | 3-Value BVA | Left `Distance` = `2.99 m`, `3.0 m`, `3.01 m` (Right `5.0 m`), Radar OK, Speed `50.0 km/h` OK, `TURN_OFF` | `2.99` → Left `BSD_WARNING`; `3.0`, `3.01` → Left `BSD_CLEAR`; Right `BSD_CLEAR` | ALG-FR-04, ALG-FR-05 |
| ALG-TC-02 | 3-Value BVA | `Vehicle_Speed` = `99.99`, `100.0`, `100.01 km/h`, objects at `1.5 m` (both sides), Radar OK, `TURN_OFF` | `99.99` → both `BSD_WARNING`; `100.0`, `100.01` → both `BSD_CLEAR` | ALG-FR-04, ALG-FR-08 |
| ALG-TC-03 | State Transition | Left object at `2.0 m` (Right `5.0 m`), `TURN_OFF` → `TURN_LEFT` (`SIGNAL_OK`) | Step 1: Left `BSD_WARNING`, Right `BSD_CLEAR`; Step 2: Left `BSD_ALERT`, Right `BSD_CLEAR` | ALG-FR-02, ALG-FR-06 |
| ALG-TC-04 | State Transition | Right object at `2.0 m` (Left `5.0 m`), `TURN_OFF` → `TURN_RIGHT` (`SIGNAL_OK`) | Step 1: Left `BSD_CLEAR`, Right `BSD_WARNING`; Step 2: Left `BSD_CLEAR`, Right `BSD_ALERT` | ALG-FR-02, ALG-FR-06 |
| ALG-TC-05 | State Transition | From Left `BSD_ALERT`, `TurnSignal = TURN_OFF` (distance still `2.0 m`) | Left transitions to `BSD_WARNING` | ALG-FR-07 |
| ALG-TC-06 | State Transition | From Left `BSD_ALERT`, `Distance` becomes `3.0 m` (while `TURN_LEFT` active) | Left transitions to `BSD_CLEAR` | ALG-FR-05 |
| ALG-TC-07 | Fault Injection | `Speed_Status = SIGNAL_FAIL` while objects at `1.5 m` (both sides) | Both sides forced to `BSD_CLEAR` | ALG-FR-09 |
| ALG-TC-08 | Fault Injection | Left `RADAR_FAIL` while Right valid at `1.5 m` | Left `BSD_CLEAR`, Right `BSD_WARNING` | ALG-FR-02, ALG-FR-03 |
| ALG-TC-09 | Fault Injection | `TurnSignal_Status = SIGNAL_FAIL` with `TURN_LEFT` & Left object at `1.5 m` | Left stays `BSD_WARNING` (no `BSD_ALERT`), Right `BSD_CLEAR` | ALG-FR-12 |
| ALG-TC-10 | State Transition (Negative) | (a) Right object at `2.0 m` (Left `5.0 m`), `TURN_OFF` → `TURN_LEFT`; (b) Left object at `2.0 m` (Right `5.0 m`), `TURN_OFF` → `TURN_RIGHT` (`SIGNAL_OK`) | Object side stays `BSD_WARNING` (no `BSD_ALERT`); clear side stays `BSD_CLEAR` in both directions | ALG-FR-02, ALG-FR-06 |
| ALG-TC-11 | Fault Injection | Right `RADAR_FAIL` with distance `1.5 m` while Left valid at `1.5 m` | Right `BSD_CLEAR`, Left `BSD_WARNING` | ALG-FR-02, ALG-FR-03 |
| ALG-TC-12 | Fault Injection | `TurnSignal_Status = SIGNAL_FAIL` with `TURN_RIGHT` & Right object at `1.5 m` | Right stays `BSD_WARNING` (no `BSD_ALERT`), Left `BSD_CLEAR` | ALG-FR-12 |

---

## 10. Revision History

| Version | Date | Author | Description |
| --- | --- | --- | --- |
| 1.0 | 2026-10-07 | Abdallah Mohamed Sedik | Initial release |
| 1.1 | 2026-12-25 | Abdallah Mohamed Sedik | Clarified boundaries (`>= 100.0`, `>= 3.0`), added `TurnSignal_Status` fail-safe, added Traceability & Verification Plan |