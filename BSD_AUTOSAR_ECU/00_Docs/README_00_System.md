# Software Requirements Specification

# 00_PRJ-002: Blind Spot Detection (BSD)

---

**Document ID:** SRS-PRJ-002
**Version:** 1.1
**Date:** 2026-12-25
**Status:** Baseline (PC MIL/SIL Ready)
**Classification:** Personal Portfolio Project
**Author:** Abdallah Mohamed Sedik
**Target ECU:** STM32F103C6 (BSD_ECU) / Host PC (MIL/SIL)

---

## 1. Introduction

### 1.1 Purpose

This document specifies the software requirements for the Blind Spot Detection (BSD) Electronic Control Unit. The BSD_ECU monitors the vehicle's blind spot zones using dual radar sensors, correlates this data with vehicle dynamics information received over CAN, and issues warning signals to the driver through LED indicators and HMI notifications.

### 1.2 Scope

The BSD_ECU operates as a CAN network node that:

- Receives raw distance data from left and right radar ECUs
- Receives vehicle speed, turn signal, gear, and steering status from upstream ECUs (ABS, BCM, EPS, TCU)
- Executes a state-machine-based detection algorithm (`BSD_CLEAR` / `BSD_WARNING` / `BSD_ALERT`)
- Transmits warning status and LED control signals to the Instrument Cluster (HMI) and Body Control Module (BCM)

This SRS covers the application-layer logic and its interaction with the AUTOSAR Classic Communication Stack (`Can`, `CanIf`, `PduR`, `Com`). Note: Gear and steering signals are validated by `BSD_VehicleSignals_SWC` and monitored by `BSD_Diagnostic_SWC`; their gating inside `BSD_Algorithm_SWC` is deferred to a future release.

### 1.3 Definitions, Acronyms, and Abbreviations

| Term | Definition |
| --- | --- |
| BSD | Blind Spot Detection |
| ECU | Electronic Control Unit |
| SWC | Software Component |
| CAN | Controller Area Network |
| HMI | Human-Machine Interface |
| BCM | Body Control Module |
| ABS | Anti-lock Braking System |
| EPS | Electric Power Steering |
| TCU | Transmission Control Unit |
| DTC | Diagnostic Trouble Code |
| MIL / SIL | Model-in-the-Loop / Software-in-the-Loop |

### 1.4 References

- RM0008 — STM32F103 Reference Manual (bxCAN peripheral)
- AUTOSAR Classic Platform — CAN Driver, CAN Interface, PDU Router, Communication Stack Specifications

---

## 2. System Overview

### 2.1 Network Architecture

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                              Vehicle CAN Network                             │
│                                                                             │
│  ┌─────────────┐             ┌─────────────────────────────────────────┐   │
│  │ Radar Left  │──0x200─────▶│               BSD_ECU                   │   │
│  │    ECU      │             │                                         │   │
│  └─────────────┘             │  ┌─────────────────────────────────┐    │   │
│                              │  │  1. BSD_RadarInput_SWC          │    │   │
│  ┌─────────────┐             │  │     validates + scales radar    │    │   │
│  │ Radar Right │──0x201─────▶│  └────────────────┬────────────────┘    │   │
│  │    ECU      │             │                   │                     │   │
│  └─────────────┘             │  ┌────────────────▼────────────────┐    │   │
│                              │  │  2. BSD_VehicleSignals_SWC      │    │   │
│  ┌─────────────┐             │  │     scales speed/gear/turn/steer│    │   │
│  │  ABS ECU    │──0x100─────▶│  └────────────────┬────────────────┘    │   │
│  └─────────────┘             │                   │                     │   │
│                              │  ┌────────────────▼────────────────┐    │   │
│  ┌─────────────┐             │  │  3. BSD_Algorithm_SWC           │    │   │
│  │    BCM      │──0x3A0─────▶│  │     CLEAR / WARNING / ALERT     │    │   │
│  └─────────────┘             │  └────────────────┬────────────────┘    │   │
│                              │                   │                     │   │
│  ┌─────────────┐             │  ┌────────────────▼────────────────┐    │   │
│  │  EPS ECU    │──0x2E0─────▶│  │  4. BSD_Warning_SWC             │    │   │
│  └─────────────┘             │  │     LED / HMI control           │    │   │
│                              │  └────────────────┬────────────────┘    │   │
│  ┌─────────────┐             │                   │                     │   │
│  │  TCU ECU    │──0x1A0─────▶│  ┌────────────────▼────────────────┐    │   │
│  └─────────────┘             │  │  5. BSD_Diagnostic_SWC          │    │   │
│                              │  │     DTC event debouncing        │    │   │
│                              │  └─────────────────────────────────┘    │   │
│                              │                                         │   │
│                              └────────────────┬────────────────────────┘   │
│                                               │                             │
│                                    ┌──────────┴──────────┐                 │
│                                    │  0x300 ──▶ HMI      │                 │
│                                    │  0x301 ──▶ BCM      │                 │
│                                    └─────────────────────┘                 │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 2.2 Software Component Decomposition

| # | SWC Name | Responsibility |
| --- | --- | --- |
| 1 | `BSD_VehicleSignals_SWC` | Scales and validates vehicle speed, turn signal, gear, and steering angle |
| 2 | `BSD_RadarInput_SWC` | Validates and scales raw radar distance data (left/right) |
| 3 | `BSD_Algorithm_SWC` | Core detection state machine (`BSD_CLEAR` / `BSD_WARNING` / `BSD_ALERT`) |
| 4 | `BSD_Warning_SWC` | Drives LED and HMI warning outputs |
| 5 | `BSD_Diagnostic_SWC` | Debounced diagnostic event reporting for monitored signals |

### 2.3 Target Platform

| Item | Value |
| --- | --- |
| Target MCU | STM32F103C6 (ARM Cortex-M3) |
| Verification Host | x86-64 PC (MATLAB/Simulink MIL, `gcc` + `pytest` SIL, Unity Unit Tests) |
| CAN Peripheral | bxCAN (single controller) |
| RTOS | MyRTOS (custom, OSEK/AUTOSAR-style, Basic/Extended tasks, Priority Ceiling Protocol) |
| Communication Stack | `Can` / `CanIf` / `PduR` / `Com` (hand-written, AUTOSAR-shaped) |

---

## 3. Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| FR-01 | System shall detect valid objects at distance `< 3.0 m` in the blind spot zone | High |
| FR-02 | System shall enter `BSD_WARNING` state when valid object distance `< 3.0 m` and highway suppression is not active | High |
| FR-03 | System shall enter `BSD_ALERT` state when in `BSD_WARNING` AND valid turn signal is active on the same side | Critical |
| FR-04 | System shall return to `BSD_CLEAR` state when object distance `>= 3.0 m` | High |
| FR-05 | System shall output LED warning signal (`LED_OFF = 0`, `LED_ON = 1`), where `LED_ON` is active in both `BSD_WARNING` and `BSD_ALERT` | High |
| FR-06 | System shall receive radar distance via CAN ID `0x200` (Left) and `0x201` (Right) | High |
| FR-07 | System shall receive vehicle speed via CAN ID `0x100` | High |
| FR-08 | System shall receive turn signal status via CAN ID `0x3A0` | High |
| FR-09 | System shall transmit warning status via CAN ID `0x300` every 20 ms | High |
| FR-10 | System shall transmit LED control via CAN ID `0x301` every 20 ms | Medium |
| FR-11 | BSD application SWCs shall execute every 20 ms | High |
| FR-12 | System shall receive and validate gear status via CAN ID `0x1A0` | Medium |
| FR-13 | System shall receive and validate steering angle via CAN ID `0x2E0` | Medium |
| FR-14 | System shall force `BSD_CLEAR` when vehicle speed `>= 100.0 km/h` (`VSPD_SUPPRESSION_THRESHOLD`) or when speed status is invalid | Medium |
| FR-15 | System shall report a diagnostic failure event (`DIAG_EVT_FAILED`) when any monitored signal fails for `DIAG_DEBOUNCE_CNT` consecutive cycles (prototype: `1` cycle / 20 ms; production target: `25` cycles / 500 ms) | Medium |

---

## 4. State Machine Specification

### 4.1 States

| State | Description |
| --- | --- |
| `BSD_CLEAR` | No object within `< 3.0 m`, or radar invalid, or highway suppression active; LED OFF |
| `BSD_WARNING` | Valid object detected at `< 3.0 m`, no same-side turn signal; LED ON |
| `BSD_ALERT` | Valid object detected at `< 3.0 m` AND valid turn signal active on the same side; LED ON |

### 4.2 Transition Table (per side)

| Current State | Condition | Next State |
| --- | --- | --- |
| `BSD_CLEAR` | Valid Radar AND `Distance < 3.0 m` AND Valid Speed AND `Speed < 100.0 km/h` | `BSD_WARNING` |
| `BSD_WARNING` | Valid Turn Signal active (same side) AND `Speed < 100.0 km/h` | `BSD_ALERT` |
| `BSD_WARNING` | `Distance >= 3.0 m` | `BSD_CLEAR` |
| `BSD_ALERT` | Turn signal deactivated OR `TurnSignal_Status == SIGNAL_FAIL` | `BSD_WARNING` |
| `BSD_ALERT` | `Distance >= 3.0 m` | `BSD_CLEAR` |
| *Any* | `Radar_Status == RADAR_FAIL` OR `Speed >= 100.0 km/h` OR `Speed_Status == SIGNAL_FAIL` | `BSD_CLEAR` |

---

## 5. Non-Functional Requirements

| ID | Requirement | Priority |
| --- | --- | --- |
| NFR-01 | `BSD_Algorithm_SWC` execution jitter shall not exceed ±2 ms | High |
| NFR-02 | CAN bus load contributed by `BSD_ECU` shall not exceed 5% at 500 kbit/s | Medium |
| NFR-03 | System shall recover from a bus-off condition automatically | Medium |
| NFR-04 | All inter-task shared data shall be protected against race conditions (RTOS critical sections / Priority Ceiling) | High |
| NFR-05 | Stack usage per task shall be monitored at runtime (stack overflow detection) | Medium |

---

## 6. CAN Signal Matrix

| CAN ID | Direction | Source/Destination | Cycle Time | DLC | Description |
| --- | --- | --- | --- | --- | --- |
| `0x200` | Rx | Radar Left ECU | Event/Periodic | 8 | Left blind spot distance & status |
| `0x201` | Rx | Radar Right ECU | Event/Periodic | 8 | Right blind spot distance & status |
| `0x100` | Rx | ABS ECU | 20 ms | 2 | Vehicle speed |
| `0x3A0` | Rx | BCM | Event | 1 | Turn signal status |
| `0x2E0` | Rx | EPS ECU | 20 ms | 2 | Steering angle |
| `0x1A0` | Rx | TCU | 20 ms | 1 | Gear status |
| `0x300` | Tx | BSD_ECU → HMI | 20 ms | 2 | Warning status |
| `0x301` | Tx | BSD_ECU → BCM | 20 ms | 1 | LED control |

---

## 7. Traceability Matrix

| Requirement ID | Implementing SWC(s) | Child SRS | SIL Test Suite & IDs | Verification Method |
| --- | --- | --- | --- | --- |
| FR-01, FR-02, FR-03, FR-04, FR-14 | `BSD_Algorithm_SWC` | `SRS-PRJ-002-ALG` | `test_alg_sil.py` (`ALG-TC-01`..`10`) | MIL (Simulink), SIL (`gcc` + `pytest`) |
| FR-05, FR-09, FR-10 | `BSD_Warning_SWC`, `Com` | `SRS-PRJ-002-WRN` | `test_wrn_sil.py` (`WRN-TC-01`..`09`, 9 cases) | MIL, SIL (100% Decision Table), Host Integration |
| FR-06 | `BSD_RadarInput_SWC` | `SRS-PRJ-002-RIN` | `test_rin_sil.py` (`RIN-TC-01`..`07`, 13 cases) | MIL, SIL (3-Value BVA, State Transition, Fault Injection) |
| FR-07, FR-08, FR-12, FR-13 | `BSD_VehicleSignals_SWC` | `SRS-PRJ-002-VSG` | `test_vsg_sil.py` (`VSG-TC-01`..`10`, 26 cases) | MIL, SIL (3-Value BVA, EP, Timeout, State Transition) |
| FR-11 | RTOS Scheduler Config | — | — | Code Review / Static Timing Config |
| FR-15 | `BSD_Diagnostic_SWC` | `SRS-PRJ-002-DIA` | `test_dia_sil.py` (`DIA-TC-01`..`06`, 10 cases) | MIL, SIL (EP, Fault Injection, State Transition, BVA) |
---

## 8. Open Items

| ID | Description | Status |
| --- | --- | --- |
| OPEN-01 | Gear (`GEAR_REVERSE`) and steering angle gating in `BSD_Algorithm_SWC` | Deferred (v2.0) |
| OPEN-02 | DTC storage mechanism (NvM) and `DIAG_DEBOUNCE_CNT` production tuning (25 cycles / 500 ms) | Open |
| OPEN-03 | Interrupt-driven CAN reception deferred to future iteration (current: polling-based) | Open |

---

## 9. Assumptions and Constraints

| ID | Description |
| --- | --- |
| AC-01 | Single CAN controller (bxCAN) available on STM32F103C6; no CAN2 gateway functionality required |
| AC-02 | All CAN IDs are Standard (11-bit); no Extended ID usage in this network segment |
| AC-03 | Bus baud rate fixed at 500 kbit/s for the lifetime of this SRS version |
| AC-04 | Plausibility checks are limited to sensor status, range validation, and timeout (specified in `SRS-PRJ-002-RIN` and `SRS-PRJ-002-VSG`) |
| AC-05 | No functional safety (ISO 26262) classification is assigned to this project; it is a portfolio/learning exercise |
| AC-06 | Configuration is hand-written (no EB Tresos or equivalent configurator available) |
| AC-07 | HIL / live target bench testing is out of scope due to lack of physical ECU/CANoe hardware |

---

## 10. Software Architecture Mapping

| AUTOSAR Layer | Module | Implementation Status |
| --- | --- | --- |
| Application Layer | `BSD_RadarInput_SWC`, `BSD_VehicleSignals_SWC`, `BSD_Algorithm_SWC`, `BSD_Warning_SWC`, `BSD_Diagnostic_SWC` | Implemented (Simulink + `autosar.tlc`) |
| RTE (simplified) | Direct function calls / shared buffers / Host Test Stubs | Implemented |
| Services Layer | `Com` (signal packing/unpacking), `PduR` (pass-through routing) | Implemented |
| ECU Abstraction | `CanIf` (PDU ↔ CAN ID mapping) | Implemented |
| MCAL | `Can` (bxCAN driver), `Port`, `Dio`, `Mcu`, `Systick`, `Gpt` | Implemented |
| Operating System | `MyRTOS` (custom OSEK/AUTOSAR-style scheduler) | Implemented |

---

## 11. Verification and Validation Plan

| Test Level | Scope | Method / Tools | Coverage / Techniques |
| --- | --- | --- | --- |
| MIL (Model-in-the-Loop) | Individual SWC Simulink models | Automated MATLAB script (`sim()`) outputting `mil_results.csv` | Functional scenarios vs SRS |
| SIL (Software-in-the-Loop) | Generated C code (`autosar.tlc`) | Host `gcc` C test harness (`sil_runner_*.exe`) + `pytest` suites | ISTQB Black-Box: 3-Value BVA, EP, Exhaustive Decision Table, State Transition, Fault Injection / Com Timeouts (`0xFF`, `0xFFFF`) |
| Unit / Integration Test | SWC interfaces & BSW (`Com`, `PduR`, `CanIf`) | Host Unity / C harness with MCAL & RTE stubs | Interface contracts & routing |
| Static Analysis | MISRA C:2012 / CWE checks | `cppcheck` automated in CI | Coding rules & defect checks |
| HIL / Bench Test | Physical STM32 & CAN bus | **Out of Scope** (no target hardware) | — |
---

## 12. Revision History

| Version | Date | Author | Description |
| --- | --- | --- | --- |
| 1.0 | 2026-10-07 | Abdallah Mohamed Sedik | Initial release |
| 1.1 | 2026-12-25 | Abdallah Mohamed Sedik | Aligned boundaries, updated V&V plan for PC MIL/SIL/Unit |
| 1.2 | 2026-12-28 | Abdallah Mohamed Sedik | Linked all 5 child SRS documents and finalized ISTQB-aligned `pytest` SIL suites in Traceability Matrix & V&V Plan |