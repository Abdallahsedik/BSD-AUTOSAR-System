# 5_PRJ-002 / SWC-05: BSD_Diagnostic_SWC

**Document ID:** SRS-PRJ-002-DIA
**Version:** 1.1
**Date:** 2026-12-25
**Status:** Baseline
**Classification:** Personal Portfolio Project
**Author:** Abdallah Mohamed Sedik
**Parent Document:** SRS-PRJ-002 (Blind Spot Detection)

---

## 1. Introduction

### 1.1 Purpose

This document specifies the software requirements for the `BSD_Diagnostic_SWC`. The SWC monitors the health status of the radar and vehicle signals. If any signal reports a failure for `DIAG_DEBOUNCE_CNT` consecutive cycles, this SWC sets the corresponding diagnostic event to `DIAG_EVT_FAILED`.

### 1.2 Scope

`BSD_Diagnostic_SWC` is responsible for:
- Reading status elements from `BSD_RadarInput_SWC` and `BSD_VehicleSignals_SWC`
- Applying an independent saturating debounce counter per signal
- Publishing `DiagEventStatus_T` (`DIAG_EVT_PASSED` / `DIAG_EVT_FAILED`) for 6 monitored events

Out of scope:
- DTC storage in NvM (handled by DEM)
- Signal validation and scaling (`BSD_RadarInput_SWC`, `BSD_VehicleSignals_SWC`)

### 1.3 Definitions, Acronyms, and Abbreviations

| Term | Definition |
| --- | --- |
| DEM | Diagnostic Event Manager |
| DTC | Diagnostic Trouble Code |
| `DiagEventStatus_T` | Enumeration describing diagnostic event status |
| Debounce | Saturating counter mechanism to filter transient faults |

---

## 2. SWC Overview

### 2.1 Interfaces Summary

| Direction | Interface | Data Element | Type |
| --- | --- | --- | --- |
| Input | `SRI_RadarData` | `Status` (Left/Right) | `RadarStatus_T` |
| Input | `SRI_VehicleData` | `Speed_Status`, `TurnSignal_Status`, `Gear_Status`, `Steering_Status` | `SignalStatus_T` |
| Output | `SRI_DiagStatus` | `Radar_Left_Event`, `Radar_Right_Event`, `Speed_Event`, `TurnSignal_Event`, `Gear_Event`, `Steering_Event` | `DiagEventStatus_T` |

### 2.2 Runnable

| Runnable | Trigger | Period |
| --- | --- | --- |
| `RE_Diagnostic_Run` | Timing event | 20 ms |

---

## 3. Data Types

**`DiagEventStatus_T`** (underlying type `uint8`; boolean types shall not be used)

| Enumerator | Value | Meaning |
| --- | --- | --- |
| `DIAG_EVT_PASSED` | 0 | Monitored signal is healthy |
| `DIAG_EVT_FAILED` | 1 | Monitored signal has failed |

---

## 4. Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| DIA-FR-01 | The SWC shall read the `Status` of Radar Left and Radar Right every cycle | High |
| DIA-FR-02 | The SWC shall read `Speed_Status`, `TurnSignal_Status`, `Gear_Status`, and `Steering_Status` every cycle | High |
| DIA-FR-03 | The SWC shall maintain an independent debounce counter for each of the 6 monitored signals | High |
| DIA-FR-04 | If a signal status is FAIL (`!= RADAR_OK` or `!= SIGNAL_OK`), the SWC shall increment its debounce counter up to `DIAG_DEBOUNCE_CNT` (saturate; shall not overflow) | High |
| DIA-FR-05 | If a signal status is OK, the SWC shall reset its corresponding debounce counter to `0` | High |
| DIA-FR-06 | The SWC shall set the event status to `DIAG_EVT_FAILED` when the debounce counter `>= DIAG_DEBOUNCE_CNT` | High |
| DIA-FR-07 | The SWC shall set the event status to `DIAG_EVT_PASSED` when the debounce counter is `0` (or `< DIAG_DEBOUNCE_CNT`) | High |
| DIA-FR-08 | The SWC shall execute every 20 ms | High |
| DIA-FR-09 | The SWC shall not use boolean types; all event statuses shall be `DiagEventStatus_T` | High |

---

## 5. Logic and Configuration

### 5.1 Monitored Events Mapping

| Event Name | Source Signal | Failure Condition |
| --- | --- | --- |
| `Radar_Left_Event` | `RadarStatus_T` (Left) | `RADAR_FAIL` |
| `Radar_Right_Event` | `RadarStatus_T` (Right) | `RADAR_FAIL` |
| `Speed_Event` | `SignalStatus_T` | `SIGNAL_FAIL` |
| `TurnSignal_Event` | `SignalStatus_T` | `SIGNAL_FAIL` |
| `Gear_Event` | `SignalStatus_T` | `SIGNAL_FAIL` |
| `Steering_Event` | `SignalStatus_T` | `SIGNAL_FAIL` |

### 5.2 Configuration Parameters

| Parameter | Description | Value |
| --- | --- | --- |
| `DIAG_DEBOUNCE_CNT` | Consecutive failed cycles before `DIAG_EVT_FAILED` | `1` (prototype; production target: `25` = 500 ms) |

---

## 6. Non-Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| DIA-NFR-01 | The SWC shall not use dynamic memory allocation | High |
| DIA-NFR-02 | The SWC code shall comply with MISRA C:2012 | High |
| DIA-NFR-03 | The SWC execution time shall be bounded | High |

---

## 7. Port Specification

| Port | Type | Interface | Access Mode |
| --- | --- | --- | --- |
| `RPort_RadarDataLeft` | Receiver | `SRI_RadarData` | Implicit receive |
| `RPort_RadarDataRight` | Receiver | `SRI_RadarData` | Implicit receive |
| `RPort_VehicleData` | Receiver | `SRI_VehicleData` | Implicit receive |
| `PPort_DiagStatus` | Sender | `SRI_DiagStatus` | Implicit send |

---

## 8. Traceability Matrix

| SWC Requirement | Parent Requirement | Verification Method |
| --- | --- | --- |
| DIA-FR-01, DIA-FR-02, DIA-FR-03 | FR-15 | MIL, SIL |
| DIA-FR-04, DIA-FR-05, DIA-FR-06, DIA-FR-07 | FR-15 | MIL, SIL, Unit Test (Fault Injection) |
| DIA-FR-08, DIA-FR-09, DIA-NFR-01..02 | FR-11 | `cppcheck` / Code Review |

---

## 9. Verification Plan

| Test ID | Scenario | Expected Result | Traceability |
| --- | --- | --- | --- |
| DIA-TC-01 | All 6 input statuses are OK (`RADAR_OK` / `SIGNAL_OK`) | All 6 events = `DIAG_EVT_PASSED` | DIA-FR-05, DIA-FR-07 |
| DIA-TC-02 | `Radar_Left` = `RADAR_FAIL` for `DIAG_DEBOUNCE_CNT` cycles, others OK | `Radar_Left_Event = DIAG_EVT_FAILED`, other 5 = `DIAG_EVT_PASSED` | DIA-FR-03, DIA-FR-06 |
| DIA-TC-03 | Each of the remaining 5 signals fails independently | Corresponding event = `DIAG_EVT_FAILED`, others unaffected | DIA-FR-03, DIA-FR-06 |
| DIA-TC-04 | Failed signal returns to OK | Counter resets to `0`, event returns to `DIAG_EVT_PASSED` | DIA-FR-05, DIA-FR-07 |
| DIA-TC-05 | Signal stays failed for 300+ consecutive cycles | Counter saturates at `DIAG_DEBOUNCE_CNT` (no `uint8` overflow); event stays `DIAG_EVT_FAILED` | DIA-FR-04 |
| DIA-TC-06 | `Radar_Left` & `Speed` fail together, then only `Speed` returns to OK | Step 1: both `DIAG_EVT_FAILED`; Step 2: `Speed_Event = DIAG_EVT_PASSED`, `Radar_Left_Event = DIAG_EVT_FAILED`, others unaffected | DIA-FR-03, DIA-FR-05, DIA-FR-06 |

---

## 10. Revision History

| Version | Date | Author | Description |
| --- | --- | --- | --- |
| 1.0 | 2026-10-07 | Abdallah Mohamed Sedik | Initial release |
| 1.1 | 2026-12-25 | Abdallah Mohamed Sedik | Added counter saturation requirement, aligned debounce note, added Traceability & Verification Plan |