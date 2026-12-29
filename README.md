# Blind Spot Detection (BSD) ECU — AUTOSAR Classic Portfolio

![BSD AUTOSAR SIL CI](https://github.com/Abdallahsedik/BSD-AUTOSAR-System/actions/workflows/ci.yml/badge.svg)
[📊 **Live V&V Reports Dashboard (GitHub Pages)**](https://abdallahsedik.github.io/BSD-AUTOSAR-System/)

> **Automotive-grade Blind Spot Detection system built using AUTOSAR Classic architecture, Model-Based Development with MATLAB/Simulink (`autosar.tlc`), a hand-written AUTOSAR RTE/BSW stack, and PC-based SIL verification.**

---

## 📋 Table of Contents

1. [Introduction and Goals](#1-introduction-and-goals)
2. [Constraints](#2-constraints)
3. [System Scope and Context](#3-system-scope-and-context)
4. [Solution Strategy](#4-solution-strategy)
5. [Verification and Validation Approach](#5-verification-and-validation-approach)
6. [Glossary](#6-glossary)
7. [Project Structure](#7-project-structure)
8. [Development Status](#8-development-status)

---

## 1. Introduction and Goals

### 1.1 Purpose

This project implements a **Blind Spot Detection (BSD) ECU** following the **AUTOSAR Classic** software architecture. The system monitors vehicle blind spots using dual radar signals received over CAN, correlates them with vehicle dynamics (speed and turn signals), and outputs driver warnings (`BSD_CLEAR`, `BSD_WARNING`, `BSD_ALERT`) and LED control signals.

The project demonstrates an end-to-end embedded software workflow:

- **Requirements Engineering (ASPICE-style):** System and per-SWC SRS documents with requirement IDs and traceability ([`00_Docs/`](BSD_AUTOSAR_ECU/00_Docs/))
- **Model-Based Development:** MATLAB/Simulink SWC models with AUTOSAR Blockset 
- **AUTOSAR Code Generation:** C code generated via Embedded Coder (`autosar.tlc`)
- **Hand-written RTE & COM Stack:** `Rte.c`/`Rte.h`, `Com`, `PduR`, `CanIf`, `Can` (bxCAN), and custom OSEK-style RTOS (`MyRTOS`)
- **PC-Based V&V:** Automated SIL testing (`gcc` + `pytest`, 82/82 passing: 75 Component + 7 Integration), `gcov` structural coverage (100% reachable across all 5 SWCs; [`Coverage_Justification.md`](BSD_AUTOSAR_ECU/05_Verification/reports/Coverage_Justification.md)), Defect Log, Requirements Traceability Matrix, static analysis (`cppcheck`), and GitHub Actions CI
### 1.2 Functional Requirements

All system-level and component-level functional requirements (`FR-01` through `FR-15`) are maintained in a single source of truth:

- **System SRS:** [`00_Docs/README_00_System.md`](BSD_AUTOSAR_ECU/00_Docs/README_00_System.md)
- **SWC Specs:** [`README_01_VSG.md`](BSD_AUTOSAR_ECU/00_Docs/README_01_VSG.md) · [`README_02_RIN.md`](BSD_AUTOSAR_ECU/00_Docs/README_02_RIN.md) · [`README_03_ALG.md`](BSD_AUTOSAR_ECU/00_Docs/README_03_ALG.md) · [`README_04_WRN.md`](BSD_AUTOSAR_ECU/00_Docs/README_04_WRN.md) · [`README_05_DIA.md`](BSD_AUTOSAR_ECU/00_Docs/README_05_DIA.md)

### 1.3 Quality Goals

| Priority | Quality Goal | Motivation |
| --- | --- | --- |
| 1 | **Safety & Fail-Safe Behavior** | Invalid radar/speed signals or highway speeds force `BSD_CLEAR` |
| 2 | **Timing Determinism** | Fixed 20 ms cyclic execution across all BSD SWCs |
| 3 | **MISRA-C:2012 Compliance** | Static allocation, no boolean status types, bounded counters |
| 4 | **Traceability** | Every `FR` traced to SWC requirements, test cases, and test reports |
| 5 | **Portability** | Hardware-independent SWCs decoupled via AUTOSAR RTE |

---

## 2. Constraints

### 2.1 Technical Constraints

| Constraint | Description |
| --- | --- |
| **AUTOSAR Classic** | Layered architecture (Application SWCs → RTE → Services → ECUAL → MCAL) |
| **MISRA-C:2012** | All generated and hand-written C code targets MISRA-C:2012 guidelines |
| **CAN Bus** | Inter-ECU communication over 11-bit Standard CAN at 500 kbps |
| **Fixed-Step Solver** | Simulink models configured for discrete fixed-step 20 ms |
| **No Dynamic Memory** | Static allocation only (`malloc`/`free` prohibited) |

### 2.2 Organizational & Environment Constraints

| Constraint | Description |
| --- | --- |
| **Tools** | MATLAB R2024a, Simulink/Embedded Coder, `gcc`, Python (`pytest`), Unity, `cppcheck`, STM32CubeIDE |
| **Target MCU** | STM32F103C6 (ARM Cortex-M3) |
| **Hand-Written BSW/RTE** | Configured and implemented manually without EB Tresos |
| **No Physical Hardware** | Radar/ABS/EPS/TCU sensors and target HIL rig are unavailable; verification is performed via PC-based MIL/SIL/Unit testing |

---

## 3. System Scope and Context

### 3.1 System Context & SWC Data Flow

```text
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
│  │  TCU ECU    │──0x1A0─────▶│  │     LED / HMI control           │    │   │
│  └─────────────┘             │  └────────────────┬────────────────┘    │   │
│                              │                   │                     │   │
│                              │  ┌────────────────▼────────────────┐    │   │
│                              │  │  5. BSD_Diagnostic_SWC          │    │   │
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

### 3.2 CAN Message Matrix

#### Receive Messages

| CAN ID | Source | Signals | DLC | Cycle |
| --- | --- | --- | --- | --- |
| `0x200` | Radar Left ECU | `Distance_Raw_L`, `Status_Raw_L` | 8 | Event / 20 ms |
| `0x201` | Radar Right ECU | `Distance_Raw_R`, `Status_Raw_R` | 8 | Event / 20 ms |
| `0x100` | ABS ECU | `Vehicle_Speed_Raw` | 2 | 20 ms |
| `0x3A0` | BCM | `Raw_turn_sig` | 1 | Event |
| `0x2E0` | EPS ECU | `Raw_steering` | 2 | 20 ms |
| `0x1A0` | TCU | `Gear_Raw` | 1 | 20 ms |

#### Transmit Messages

| CAN ID | Destination | Signals | DLC | Cycle |
| --- | --- | --- | --- | --- |
| `0x300` | Instrument Cluster (HMI) | `Warning_State_Left`, `Warning_State_Right` | 2 | 20 ms |
| `0x301` | BCM | `LED_Left`, `LED_Right` | 1 | 20 ms |

---

## 4. Solution Strategy

| Decision | Choice | Reason |
| --- | --- | --- |
| **SW Architecture** | AUTOSAR Classic | Industry standard for automotive ECUs |
| **SWC Development** | Simulink + `autosar.tlc` | Model-Based Design & automated C code generation |
| **BSW Implementation** | Hand-written C | Deep control over `Com`, `PduR`, `CanIf`, and `Can` |
| **RTE Integration** | Hand-written `Rte.c` | Maps SWC ports to COM buffers and host test stubs |
| **Scheduling** | Custom OSEK RTOS (`MyRTOS`) | Deterministic 20 ms periodic scheduling with Priority Ceiling |

---

## 5. Verification and Validation Approach

Because physical radar sensors and target HIL hardware are not available, verification is executed through a structured **PC-based V&V pipeline**:

```text
SRS (00_Docs/) ──▶ SIL Testing (gcc + pytest) ──▶ Defect Log & RTM ──▶ Static Analysis (cppcheck) ──▶ GitHub Actions CI
```

- **Component SIL (Unit):** Generated C code for all 5 SWCs is compiled on host (`gcc -Wall -std=c99 --coverage`) with isolated RTE stubs and verified against SRS requirements using `pytest` (75/75 passed).
- **Component Integration SIL:** All 5 SWCs are linked together with a zero-stub `rte_integration.c` (mocking only BSW `Com`) and executed in a fixed 20 ms cyclic order (`RIN` → `VSG` → `ALG` → `WRN` → `DIA`) across 7 end-to-end scenarios covering startup qualification, warning-to-alert transitions, highway speed suppression scaling, radar timeout fault propagation, 3-cycle recovery, speed-timeout safety interlock, and cross-side turn signal independence (7/7 passed).
- **BSW Unit & Integration Tests (Unity TDD):** All 3 hand-written BSW modules (`PduR`, `CanIf`, `Com`) are unit- and integration-tested on host via `gcc` + Unity-style harnesses with spy stubs (45/45 passed: `PduR` 10/10, `CanIf` 14/14, `Com` 15/15, BSW Integration 6/6).
- **Structural Coverage (`gcov`):** `gcov -b` runs across all 5 SWCs and 3 BSW modules in CI — 4/5 SWCs, `PduR.c`, and `CanIf.c` at 100% raw line/branch/call, and `VehicleSignals.c` and `Com.c` justified in [`Coverage_Justification.md`](BSD_AUTOSAR_ECU/05_Verification/reports/Coverage_Justification.md).
- **Defect Tracking & Traceability:** 14 defects tracked — 10 closed (`DEF-001`..`DEF-007` SIL, `DEF-012`..`DEF-014` BSW) and 4 open requirement defects from SRS review (`DEF-008`..`DEF-011`) in [`Defect_Log.md`](BSD_AUTOSAR_ECU/05_Verification/reports/Defect_Log.md); full FR-to-TC mapping in [`Traceability_Matrix.md`](BSD_AUTOSAR_ECU/00_Docs/Traceability_Matrix.md).
- **Static Analysis & MISRA:** `cppcheck --std=c99 --enable=warning,style,performance` and `cppcheck --std=c99 --addon=misra` run across all 5 SWCs and 3 BSW modules.
- **CI/CD:** GitHub Actions (`.github/workflows/ci.yml`) compiles and runs all 82 SIL tests + 45 BSW Unity tests with `--coverage`, generates `gcov` branch reports, runs `cppcheck` and MISRA C:2012 checks, uploads HTML/coverage artifacts, and deploys rendered HTML reports to [GitHub Pages](https://abdallahsedik.github.io/BSD-AUTOSAR-System/) on every push to `main`.
- **HIL / Physical Bench Testing:** Out of scope (no target ECU/CANoe hardware).
---

## 6. Glossary

| Term | Definition |
| --- | --- |
| **AUTOSAR** | AUTomotive Open System ARchitecture |
| **BSD** | Blind Spot Detection |
| **BSW** | Basic Software — AUTOSAR middleware |
| **CanIf** | CAN Interface module |
| **Com** | Communication module — signal packing/unpacking |
| **DTC** | Diagnostic Trouble Code |
| **MBD** | Model-Based Development |
| **MCAL** | Microcontroller Abstraction Layer |
| **MIL / SIL** | Model-in-the-Loop / Software-in-the-Loop |
| **MISRA** | Motor Industry Software Reliability Association |
| **PDU / PduR** | Protocol Data Unit / PDU Router module |
| **RTE** | Runtime Environment — SWC to BSW interface |
| **SWC** | Software Component |

---

## 7. Project Structure

```text
📁 BSD_AUTOSAR_ECU/
│
│
├── 📁 00_Docs/                   # Software Requirements Specifications (SRS)
│   ├── README_00_System.md       # System overview & CAN Matrix
│   ├── README_01_VSG.md          # Vehicle Signals SWC Requirements
│   ├── README_02_RIN.md          # Radar Input SWC Requirements
│   ├── README_03_ALG.md          # Algorithm SWC Requirements
│   ├── README_04_WRN.md          # Warning SWC Requirements
│   ├── README_05_DIA.md          # Diagnostic SWC Requirements
│   └── Traceability_Matrix.md    # End-to-end FR -> SWC -> TC -> Status
│
├── 📁 01_arxml/                   # AUTOSAR XML system & SWC descriptions (.arxml)
|
├── 📁 02_Matlab/                 # MATLAB initialization 
│   
│   └── BSD_*_Init.m              # Calibration parameters & configs
│
├── 📁 03_Simulink/               # Simulink SWC Models (.slx)
│   ├── Algorithm.slx
│   ├── RadarInput.slx
│   ├── VehicleSignals.slx
│   ├── Warning.slx
│   └── Diagnostic.slx
│
├── 📁 04_STM32_Application/      # STM32CubeIDE Project
│   ├── App_layer/                # Generated C-code (SWCs)
│   ├── Rte/                      # Hand-written RTE (Rte.c, Rte.h, Rte_Type.h)
│   ├── BSW/                      # Com, PduR, CanIf
│   ├── MCAL/                     # Can, Port, Dio, Mcu
│   ├── OS/                       # Custom OSEK-style RTOS (MyRTOS)
│   └── main.c                    # ECU initialization & OS startup
│
├── 📁 05_Verification/           # PC-based V&V (MIL / SIL / Unit / Static Analysis)
│   ├── bsw/                      # BSW Unity TDD tests (PduR, CanIf, Com + Integration — 45 tests)
│   ├── sil/                      # Host gcc harnesses, Component SIL suites (75 tests)
│   │   └── integration/          # 5-SWC Integration SIL runner & pytest suite (7 tests)
│   └── reports/                  # pytest HTML reports & cppcheck output
|
└── README.md                     # Project overview
```

---

## 8. Development Status

```text
Phase 1 — Core BSD Implementation (Completed)
├── ✅ AUTOSAR SWCs (Simulink + AUTOSAR Blockset)
├── ✅ Code generation (autosar.tlc)
├── ✅ Can driver (bxCAN), CanIf, PduR, Com module
├── ✅ Custom OSEK RTOS (MyRTOS) integration
└── ✅ Hand-written RTE integration

Phase 2 — Verification & Validation (Completed — SIL + Integration + CI)
├── ✅ System & SWC SRS Baselining (00_Docs/)
├── ✅ Component SIL Testing: 75/75 Passed (VSG 26, RIN 13, ALG 17, WRN 9, DIA 10)
├── ✅ Component Integration SIL: 7/7 Passed (5-SWC chain, zero-stub RTE)
├── ✅ BSW Unit & Integration Testing (Unity TDD): 45/45 Passed (PduR 10, CanIf 14, Com 15, Int 6)
├── ✅ Structural Coverage: gcov -b in CI (4/5 SWCs, PduR & CanIf 100%; remaining justified in Coverage_Justification.md)
├── ✅ Defect Log: 10 Closed (DEF-001..007, DEF-012..014) · 4 Open Req. Defects (DEF-008..011)
├── ✅ Static Analysis & MISRA: cppcheck + --addon=misra (5 SWCs + 3 BSW modules)
├── ✅ GitHub Actions CI (.github/workflows/ci.yml — 82 SIL + 45 BSW tests)
└── 🔲 FR-11 Static Timing Review (MyRTOS / main.c)

Phase 3 — Diagnostics & Future Extensions (Planned)
├── 🔲 CanTp & Dcm (UDS services)
├── 🔲 NvM (DTC fault storage)
└── 🔲 Gear / Steering gating in BSD_Algorithm_SWC
```
### Open Requirement Defects (Tracked in [`Defect_Log.md`](BSD_AUTOSAR_ECU/05_Verification/reports/Defect_Log.md))
- **`DEF-008` (High / Safety):** Near-field target (`< 0.50 m`, raw `< 50`) raises `RADAR_FAIL` and clears warning instead of clamping to warning.
- **`DEF-009` (Medium):** No hysteresis at `3.0 m` (`<= 3.0 m` enter, `>= 3.5 m` exit needed to stop flicker).
- **`DEF-010` (Medium):** All 6 diagnostics report `FAILED` during the first 2 startup cycles before 3-sample qualification.
- **`DEF-011` (Low / UX):** Standstill warning fires at `0 km/h` (no lower speed threshold, e.g., `10 km/h <= Speed < 100 km/h`).
---

## Author

**Abdallah Mohamed Sedik** — Embedded Software & Automotive V&V Engineer
AUTOSAR Classic | Model-Based Development | MIL/SIL Testing

---

*Built with MATLAB R2024a + STM32CubeIDE + Python (`pytest`) | AUTOSAR Classic 4.x *