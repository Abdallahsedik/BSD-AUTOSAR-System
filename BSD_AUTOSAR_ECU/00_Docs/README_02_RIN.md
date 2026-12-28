# 2_PRJ-002 / SWC-02: BSD_RadarInput_SWC

|  |  |
| --- | --- |
| **Document ID** | SRS-PRJ-002-RIN |
| **Version** | 1.1 |
| **Date** | 2026-12-25 |
| **Status** | Baseline |
| **Classification** | Personal Portfolio Project |
| **Author** | Abdallah Mohamed Sedik |
| **Parent Document** | SRS-PRJ-002 (Blind Spot Detection) |

---

## 1. Introduction

### 1.1 Purpose

This document specifies the software requirements for the **BSD_RadarInput_SWC**. The SWC receives raw radar data for the left and right blind spot zones, validates it, converts it to meters, and publishes a distance value with a `RadarStatus_T` validity status for each side to `BSD_Algorithm_SWC`.

### 1.2 Scope

`BSD_RadarInput_SWC` is responsible for:
- Reading raw distance and sensor status for Left Radar (CAN `0x200`) and Right Radar (CAN `0x201`)
- Validating the data (sensor status code and raw range check)
- Scaling raw distance to meters
- Publishing `Distance` and `RadarStatus_T` per side

Out of scope:
- Object detection state machine (`BSD_Algorithm_SWC`)
- Highway-speed suppression (`BSD_Algorithm_SWC`)
- DTC reporting (`BSD_Diagnostic_SWC`)
- CAN reception and signal unpacking (`Can` / `CanIf` / `PduR` / `Com`)

### 1.3 Definitions, Acronyms, and Abbreviations

| Term | Definition |
| --- | --- |
| BSD | Blind Spot Detection |
| SWC | Software Component |
| RTE | Runtime Environment |
| `RadarStatus_T` | Enumeration describing radar data validity (`RADAR_OK` / `RADAR_FAIL`) |

### 1.4 References

- SRS-PRJ-002: Software Requirements Specification, Blind Spot Detection (BSD)
- AUTOSAR Classic Platform: Software Component Template Specifications
- MISRA C:2012 Guidelines

---

## 2. SWC Overview

### 2.1 Position in the Architecture

```
  Radar Left ECU ──0x200──┐
                          ▼
                  ┌──────────────┐     ┌──────────────────────────┐     ┌────────────────────┐
                  │  Com (Rx)    │────▶│   BSD_RadarInput_SWC     │────▶│  BSD_Algorithm_SWC │
                  └──────────────┘     │                          │     └────────────────────┘
                          ▲            │  validate → scale →      │
  Radar Right ECU ─0x201──┘            │  publish status          │
                                       └──────────────────────────┘
```

### 2.2 Interfaces Summary

| Direction | Interface | Content |
| --- | --- | --- |
| Input (Left) | `SRI_RadarRaw` | `Distance_Raw` (`uint16`), `Status_Raw` (`uint8`) from CAN `0x200` |
| Input (Right) | `SRI_RadarRaw` | `Distance_Raw` (`uint16`), `Status_Raw` (`uint8`) from CAN `0x201` |
| Output (Left) | `SRI_RadarData` | `Distance` (`float32`, meters), `Status` (`RadarStatus_T`) |
| Output (Right) | `SRI_RadarData` | `Distance` (`float32`, meters), `Status` (`RadarStatus_T`) |

### 2.3 Runnable

| Runnable | Trigger | Period |
| --- | --- | --- |
| `RE_RadarInput_Run` | Timing event | 20 ms |

---

## 3. Data Types

### 3.1 `RadarStatus_T`

Underlying type `uint8`. Boolean types shall not be used.

| Enumerator | Value | Meaning |
| --- | --- | --- |
| `RADAR_OK` | 0 | Radar data is valid and can be used by the algorithm |
| `RADAR_FAIL` | 1 | Radar data is invalid, missing, or out of range and shall not be used |

---

## 4. Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| RIN-FR-01 | The SWC shall read `Distance_Raw` and `Status_Raw` of the left radar (CAN `0x200`) every execution cycle | High |
| RIN-FR-02 | The SWC shall read `Distance_Raw` and `Status_Raw` of the right radar (CAN `0x201`) every execution cycle | High |
| RIN-FR-03 | The SWC shall process the left and right channels independently; a failure on one side shall not affect the other | High |
| RIN-FR-04 | The SWC shall set channel status to `RADAR_FAIL` when `Status_Raw != RADAR_STATUS_VALID_CODE` (`0x00`) | High |
| RIN-FR-05 | The SWC shall set channel status to `RADAR_FAIL` when `Distance_Raw` is outside `[RADAR_RAW_MIN, RADAR_RAW_MAX]` (`[50, 500]` inclusive) | High |
| RIN-FR-06 | The SWC shall set channel status to `RADAR_OK` only when `RADAR_RECOVERY_CNT` (`3`) consecutive valid samples have been received | Critical |
| RIN-FR-07 | When status is `RADAR_OK`, the SWC shall convert distance using `Distance = Distance_Raw × RADAR_RESOLUTION_M` | High |
| RIN-FR-08 | When status is `RADAR_FAIL`, the SWC shall output `RADAR_DIST_FAILSAFE_M` (`10.0 m`) | High |
| RIN-FR-09 | The SWC shall initialize both channels to `RADAR_FAIL` at startup and keep `RADAR_FAIL` until `RADAR_RECOVERY_CNT` consecutive valid samples are received | High |
| RIN-FR-10 | Any invalid sample during recovery shall reset that channel's recovery counter to `0` | Medium |
| RIN-FR-11 | The SWC shall write distance and status of a channel in the same execution cycle | High |
| RIN-FR-12 | The SWC shall execute every 20 ms | High |
| RIN-FR-13 | The SWC shall not use boolean types for any status signal; all validity information shall be exchanged as `RadarStatus_T` | High |

---

## 5. Validation Logic

### 5.1 Per-Channel Decision Table

| `Status_Raw == 0x00` | `Distance_Raw` in `[50, 500]` | Counter >= 3 | Result Status | Distance Output |
| --- | --- | --- | --- | --- |
| No | Any | Reset to 0 | `RADAR_FAIL` | `10.0 m` |
| Yes | No | Reset to 0 | `RADAR_FAIL` | `10.0 m` |
| Yes | Yes | `< 3` | `RADAR_FAIL` | `10.0 m` |
| Yes | Yes | `>= 3` | `RADAR_OK` | `Distance_Raw × 0.01` |

### 5.2 Status Transitions

| Current Status | Condition | Next Status |
| --- | --- | --- |
| `RADAR_FAIL` (init or faulted) | `RADAR_RECOVERY_CNT` (3) consecutive valid samples (RIN-FR-06, RIN-FR-09) | `RADAR_OK` |
| `RADAR_OK` | Invalid sensor status OR out-of-range distance (counter resets to 0) | `RADAR_FAIL` |
| `RADAR_FAIL` | Failure active OR fewer than 3 consecutive valid samples | `RADAR_FAIL` |

### 5.3 Configuration Parameters

| Parameter | Description | Value |
| --- | --- | --- |
| `RADAR_RAW_MIN` | Minimum valid raw distance (inclusive) | `50` |
| `RADAR_RAW_MAX` | Maximum valid raw distance (inclusive) | `500` |
| `RADAR_RESOLUTION_M` | Meters per raw count | `0.01` |
| `RADAR_DIST_FAILSAFE_M` | Distance output while `RADAR_FAIL` | `10.0` |
| `RADAR_RECOVERY_CNT` | Consecutive valid samples needed to recover | `3` |
| `RADAR_STATUS_VALID_CODE` | `Status_Raw` code meaning "sensor healthy" | `0x00` |

---

## 6. Non-Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| RIN-NFR-01 | The SWC shall not use dynamic memory allocation | High |
| RIN-NFR-02 | The SWC code shall comply with MISRA C:2012 | High |
| RIN-NFR-03 | The SWC shall be deterministic | High |
| RIN-NFR-04 | Execution time per cycle shall be bounded (parent NFR-01) | High |
| RIN-NFR-05 | Shared data written by the SWC shall be protected against race conditions (parent NFR-04) | High |

---

## 7. Port Specification

| Port | Type | Interface | Data Elements |
| --- | --- | --- | --- |
| `RPort_RadarLeft` | Receiver | `SRI_RadarRaw` | `Distance_Raw` (`uint16`), `Status_Raw` (`uint8`) |
| `RPort_RadarRight` | Receiver | `SRI_RadarRaw` | `Distance_Raw` (`uint16`), `Status_Raw` (`uint8`) |
| `PPort_RadarLeft` | Sender | `SRI_RadarData` | `Distance` (`float32`), `Status` (`RadarStatus_T`) |
| `PPort_RadarRight` | Sender | `SRI_RadarData` | `Distance` (`float32`), `Status` (`RadarStatus_T`) |

---

## 8. Traceability Matrix

| SWC Requirement | Parent Requirement | Verification Method |
| --- | --- | --- |
| RIN-FR-01, RIN-FR-02, RIN-FR-03 | FR-06 | MIL, SIL |
| RIN-FR-04, RIN-FR-05, RIN-FR-06 | FR-06, AC-04 | MIL, SIL, Unit Test |
| RIN-FR-07, RIN-FR-08 | FR-01, FR-02 | MIL, SIL |
| RIN-FR-09, RIN-FR-10 | FR-15 | MIL, SIL (Fault Injection) |
| RIN-FR-12 | FR-11 | Code Review |
| RIN-FR-13, RIN-NFR-01, RIN-NFR-02 | NFR-01, NFR-04 | `cppcheck` / Code Review |

---

## 9. Verification Plan (MIL / SIL Test Vectors)

**Global Preconditions:** Step size = `20 ms`, parameters per Section 5.3.

| Test ID | ISTQB Technique | Scenario | Expected Result | Traceability |
| --- | --- | --- | --- | --- |
| RIN-TC-01 | State Transition (Startup) | Valid inputs `(100, 0x00)` / `(150, 0x00)` for startup cycles 1–3 | Cycles 1–2: both `10.0 m, RADAR_FAIL`; Cycle 3: Left `1.0 m, RADAR_OK`, Right `1.5 m, RADAR_OK` | RIN-FR-06, RIN-FR-07, RIN-FR-09 |
| RIN-TC-02 | 3-Value BVA | Left `Distance_Raw` = `49`, `50`, `51`, `499`, `500`, `501` (Right = `100, 0x00`) | `50..500` → `RADAR_OK` (`0.50`, `0.51`, `4.99`, `5.00 m`); `49`, `501` → `RADAR_FAIL` (`10.0 m`); Right stays `1.0 m, RADAR_OK` | RIN-FR-03, RIN-FR-05, RIN-FR-07, RIN-FR-08 |
| RIN-TC-03 | Fault Injection / Negative | Left `Status_Raw` = `0x01` & `0xFF` after valid startup | Left → `10.0 m, RADAR_FAIL`; Right stays `1.0 m, RADAR_OK` | RIN-FR-03, RIN-FR-04, RIN-FR-08 |
| RIN-TC-04 | Fault Injection | Left `Distance_Raw` = `0xFFFF` (`65535`, timeout) after valid startup | Left → `10.0 m, RADAR_FAIL`; Right stays `1.0 m, RADAR_OK` | RIN-FR-05, RIN-FR-08 |
| RIN-TC-05 | State Transition (Recovery) | Fault (`49, 0x00`) followed by 3 valid samples (`200, 0x00`) | Valid ×2: still `RADAR_FAIL`; Valid ×3: both `2.0 m, RADAR_OK` | RIN-FR-06, RIN-FR-07 |
| RIN-TC-06 | State Transition (Reset) | Valid ×2 → Invalid (`501, 0x00`) → Valid ×3 | Resets counter on invalid; remains `RADAR_FAIL` on cycle 5, becomes `2.0 m, RADAR_OK` on cycle 6 | RIN-FR-06, RIN-FR-10 |
| RIN-TC-07 | Fault Injection & Independence | After valid startup, fault Right (`501, 0x01`) while Left stays (`100, 0x00`) | Right → `10.0 m, RADAR_FAIL`; Left stays `1.0 m, RADAR_OK` | RIN-FR-03, RIN-FR-04, RIN-FR-08 |
---

## 10. Assumptions and Constraints

| ID | Description |
| --- | --- |
| AC-01 | Radar ECUs transmit on CAN IDs `0x200` (left) and `0x201` (right); unpacked by `Com` |
| AC-02 | Plausibility checks are limited to sensor status and range |
| AC-03 | `BSD_Algorithm_SWC` ignores distance whenever status is `RADAR_FAIL` |
| AC-04 | No functional safety (ISO 26262) classification is assigned |

---

## 11. Revision History

| Version | Date | Author | Description |
| --- | --- | --- | --- |
| 1.0 | 2026-10-07 | Abdallah Mohamed Sedik | Initial release |
| 1.1 | 2026-12-25 | Abdallah Mohamed Sedik | Aligned startup to 3-cycle recovery, fixed MIL test numbering and traceability |