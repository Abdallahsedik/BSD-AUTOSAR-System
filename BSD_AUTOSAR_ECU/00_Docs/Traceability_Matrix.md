# Requirements Traceability Matrix (RTM) — BSD ECU

**Project:** 00_PRJ-002 (Blind Spot Detection)  
**Parent SRS:** `README_00_System.md` (v1.1)  
**Last Updated:** 2026-12-25  

---

## 1. End-to-End Traceability (System → SWC → Code → Test)

| System Req | SWC Req | SWC / Module | Test Case ID(s) | Test Level | Status |
| --- | --- | --- | --- | --- | --- |
| **FR-01** | `RIN-FR-07`, `ALG-FR-04` | `BSD_RadarInput_SWC`, `BSD_Algorithm_SWC` | `MIL-RIN-01`, `MIL-RIN-07`, `ALG-TC-01`, `ALG-TC-02` | MIL, SIL | Not Run |
| **FR-02** | `ALG-FR-04` | `BSD_Algorithm_SWC` (`RE_Algorithm_Run`) | `ALG-TC-02` | MIL, SIL | Not Run |
| **FR-03** | `ALG-FR-06`, `VSG-FR-10` | `BSD_Algorithm_SWC`, `BSD_VehicleSignals_SWC` | `ALG-TC-03`, `VSG-TC-03` | MIL, SIL | Not Run |
| **FR-04** | `ALG-FR-05` | `BSD_Algorithm_SWC` (`RE_Algorithm_Run`) | `ALG-TC-01`, `ALG-TC-05` | MIL, SIL | Not Run |
| **FR-05** | `WRN-FR-03`..`WRN-FR-06` | `BSD_Warning_SWC` (`Warning_Step`) | `WRN-TC-01`..`WRN-TC-04` | MIL, SIL, Unit | Not Run |
| **FR-06** | `RIN-FR-01`..`RIN-FR-06` | `BSD_RadarInput_SWC`, `Com` | `MIL-RIN-02`..`MIL-RIN-06` | MIL, SIL, Unit | PASS (SIL) |
| **FR-07** | `VSG-FR-01`, `VSG-FR-06`, `VSG-FR-07` | `BSD_VehicleSignals_SWC` (`VehicleSignals_Step`) | `VSG-TC-01`, `VSG-TC-02`, `VSG-TC-09` | MIL, SIL | PASS (SIL)|
| **FR-08** | `VSG-FR-02`, `VSG-FR-10`, `VSG-FR-11` | `BSD_VehicleSignals_SWC` (`VehicleSignals_Step`) | `VSG-TC-03`, `VSG-TC-04` | MIL, SIL | PASS (SIL) |
| **FR-09** | `WRN-FR-02` | `BSD_Warning_SWC`, `Com` (`0x300`) | `WRN-TC-01`, `WRN-TC-03` | MIL, SIL, Integration | Not Run |
| **FR-10** | `WRN-FR-03`..`WRN-FR-06` | `BSD_Warning_SWC`, `Com` (`0x301`) | `WRN-TC-02`, `WRN-TC-04` | MIL, SIL, Integration | Not Run |
| **FR-11** | `ALG-FR-10`, `RIN-FR-12`, `VSG-FR-19`, `WRN-FR-08`, `DIA-FR-08` | `MyRTOS` / `main.c` | Code Review (20 ms task period) | Static Review | Not Run |
| **FR-12** | `VSG-FR-03`, `VSG-FR-12`, `VSG-FR-13` | `BSD_VehicleSignals_SWC` | `VSG-TC-05`, `VSG-TC-06` | MIL, SIL | PASS (SIL)|
| **FR-13** | `VSG-FR-04`, `VSG-FR-08`, `VSG-FR-09` | `BSD_VehicleSignals_SWC` | `VSG-TC-07`, `VSG-TC-08` | MIL, SIL | PASS (SIL) |
| **FR-14** | `ALG-FR-08`, `ALG-FR-09` | `BSD_Algorithm_SWC` | `ALG-TC-06`, `ALG-TC-07` | MIL, SIL | Not Run |
| **FR-15** | `DIA-FR-01`..`DIA-FR-07`, `ALG-FR-03`, `ALG-FR-12` | `BSD_Diagnostic_SWC`, `BSD_Algorithm_SWC` | `DIA-TC-01`..`DIA-TC-05`, `ALG-TC-08`, `ALG-TC-09` | MIL, SIL, Fault Injection | Not Run |

---

## 2. Coverage Summary

- **Total System Functional Requirements:** 15 (`FR-01` .. `FR-15`)
- **Requirements Covered by Test Cases / Review:** 15 / 15 (100%)
- **Executed:** 0 / 15 *(Update after running MIL & SIL suites)*
- **Failed / Open Defects:** Tracked in `05_Verification/reports/`