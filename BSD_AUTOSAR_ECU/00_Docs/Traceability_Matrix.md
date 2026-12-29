# Requirements Traceability Matrix (RTM) — BSD ECU

**Project:** 00_PRJ-002 (Blind Spot Detection)  
**Parent SRS:** `README_00_System.md` (v1.1)  
**Last Updated:** 2026-12-29  

---

## 1. End-to-End Traceability (System → SWC → Code → Test)

| System Req | SWC Req | SWC / Module | Test Case ID(s) | Test Level | Report | Status |
| --- | --- | --- | --- | --- | --- | --- |
| **FR-01** | `RIN-FR-07`, `RIN-FR-08`, `ALG-FR-04` | `BSD_RadarInput_SWC`, `BSD_Algorithm_SWC` | `rin_tc01`, `rin_tc02`, `rin_tc05`, `alg_tc01`, `alg_tc02` | SIL | `rin_sil_report.html`, `alg_sil_report.html` | **PASS (SIL)** |
| **FR-02** | `ALG-FR-02`, `ALG-FR-04` | `BSD_Algorithm_SWC` (`RE_Algorithm_Run`) | `alg_tc01`, `alg_tc02` | SIL | `alg_sil_report.html` | **PASS (SIL)** |
| **FR-03** | `ALG-FR-06`, `ALG-FR-07`, `VSG-FR-10` | `BSD_Algorithm_SWC`, `BSD_VehicleSignals_SWC` | `alg_tc03`, `alg_tc04`, `alg_tc05`, `alg_tc10` (L/R), `vsg_tc03`, `int_tc07` | SIL + Int | `alg_sil_report.html`, `vsg_sil_report.html`, `ci_sil_report.html` | **PASS (SIL)** |
| **FR-04** | `ALG-FR-05` | `BSD_Algorithm_SWC` (`RE_Algorithm_Run`) | `alg_tc01`, `alg_tc06` | SIL | `alg_sil_report.html` | **PASS (SIL)** |
| **FR-05** | `WRN-FR-01`, `WRN-FR-03..WRN-FR-07` | `BSD_Warning_SWC` (`Warning_Step`) | `wrn_tc01..wrn_tc09` | SIL | `wrn_sil_report.html` | **PASS (SIL)** |
| **FR-06** | `RIN-FR-01..RIN-FR-10` | `BSD_RadarInput_SWC`, `Com` | `rin_tc01..rin_tc07` | SIL | `rin_sil_report.html` | **PASS (SIL)** |
| **FR-07** | `VSG-FR-01`, `VSG-FR-05..VSG-FR-07`, `VSG-FR-14..VSG-FR-17` | `BSD_VehicleSignals_SWC` (`RE_VehicleSignals_Run`) | `vsg_tc01`, `vsg_tc07..vsg_tc10` | SIL | `vsg_sil_report.html` | **PASS (SIL)** |
| **FR-08** | `VSG-FR-02`, `VSG-FR-10`, `VSG-FR-11`, `VSG-FR-14`, `VSG-FR-15` | `BSD_VehicleSignals_SWC` (`RE_VehicleSignals_Run`) | `vsg_tc03`, `vsg_tc04`, `vsg_tc08` | SIL | `vsg_sil_report.html` | **PASS (SIL)** |
| **FR-09** | `WRN-FR-01`, `WRN-FR-02`, `WRN-FR-07` | `BSD_Warning_SWC`, `Com` (`0x300`) | `wrn_tc01..wrn_tc09` | SIL | `wrn_sil_report.html` | **PASS (SIL)** |
| **FR-10** | `WRN-FR-03..WRN-FR-07` | `BSD_Warning_SWC`, `Com` (`0x301`) | `wrn_tc01..wrn_tc09` | SIL | `wrn_sil_report.html` | **PASS (SIL)** |
| **FR-11** | `ALG-FR-10`, `RIN-FR-12`, `VSG-FR-19`, `WRN-FR-08`, `DIA-FR-08` | `MyRTOS` / `main.c` | Code Review (20 ms task period) | Static Review | — | Not Run |
| **FR-12** | `VSG-FR-03`, `VSG-FR-12`, `VSG-FR-13`, `VSG-FR-14`, `VSG-FR-15` | `BSD_VehicleSignals_SWC` | `vsg_tc05`, `vsg_tc06`, `vsg_tc08` | SIL | `vsg_sil_report.html` | **PASS (SIL)** |
| **FR-13** | `VSG-FR-04`, `VSG-FR-08`, `VSG-FR-09`, `VSG-FR-14` | `BSD_VehicleSignals_SWC` | `vsg_tc02`, `vsg_tc08` | SIL | `vsg_sil_report.html` | **PASS (SIL)** |
| **FR-14** | `ALG-FR-08`, `ALG-FR-09` | `BSD_Algorithm_SWC` | `alg_tc02`, `alg_tc07` | SIL | `alg_sil_report.html` | **PASS (SIL)** |
| **FR-15** | `DIA-FR-01..DIA-FR-07`, `ALG-FR-03`, `ALG-FR-12` | `BSD_Diagnostic_SWC`, `BSD_Algorithm_SWC` | `dia_tc01..dia_tc06`, `alg_tc08`, `alg_tc09`, `alg_tc11`, `alg_tc12` | SIL | `dia_sil_report.html`, `alg_sil_report.html` | **PASS (SIL)** |

---

## 2. SIL Verification Summary

| SWC | Suite | Passed | Failed | Skipped | Report |
| --- | --- | --- | --- | --- | --- |
| `BSD_VehicleSignals_SWC` | `test_vsg_sil.py` | 26 | 0 | 0 | `05_Verification/reports/vsg_sil_report.html` |
| `BSD_RadarInput_SWC` | `test_rin_sil.py` | 13 | 0 | 0 | `05_Verification/reports/rin_sil_report.html` |
| `BSD_Algorithm_SWC` | `test_alg_sil.py` | 17 | 0 | 0 | `05_Verification/reports/alg_sil_report.html` |
| `BSD_Warning_SWC` | `test_wrn_sil.py` | 9 | 0 | 0 | `05_Verification/reports/wrn_sil_report.html` |
| `BSD_Diagnostic_SWC` | `test_dia_sil.py` | 10 | 0 | 0 | `05_Verification/reports/dia_sil_report.html` |
| **Integration (5-SWC chain)** | `integration/test_bsd_integration_sil.py` | 7 | 0 | 0 | `ci_sil_report.html` (CI / Pages) |
| **Total** | **6 suites** | **82** | **0** | **0** | — |

---

## 3. Coverage & Defect Summary

- **Total System Functional Requirements:** 15 (`FR-01` .. `FR-15`)
- **SIL Verified:** 14 / 15 (`FR-11` pending static code review of `MyRTOS` / `main.c`)
- **Structural Coverage (`gcov -b`):** 4/5 SWCs at 100% raw line/branch/call; `VehicleSignals.c` justified — see [Coverage_Justification.md](../05_Verification/reports/Coverage_Justification.md)
- **Defects Logged:** 11 total — **7 Closed** (`DEF-001`..`DEF-007`) + **4 Open Requirement Defects** (`DEF-008`..`DEF-011`) — see [Defect_Log.md](../05_Verification/reports/Defect_Log.md)

---

## 4. Pending / Non-SIL Requirements (Known Gaps)

| SWC Req | SWC | Status | Notes |
| --- | --- | --- | --- |
| `ALG-FR-01` | `BSD_Algorithm_SWC` | Pending | Not yet mapped to a SIL test case |
| `ALG-FR-11` | `BSD_Algorithm_SWC` | Pending | Not yet mapped to a SIL test case |
| `RIN-FR-11` | `BSD_RadarInput_SWC` | Pending | Not yet mapped to a SIL test case |
| `RIN-FR-13` | `BSD_RadarInput_SWC` | Pending | Not yet mapped to a SIL test case |
| `VSG-FR-18` | `BSD_VehicleSignals_SWC` | Pending | Not yet mapped to a SIL test case |
| `VSG-FR-20` | `BSD_VehicleSignals_SWC` | Pending | Not yet mapped to a SIL test case |
| `WRN-FR-09` | `BSD_Warning_SWC` | Pending | Not yet mapped to a SIL test case |
| `DIA-FR-09` | `BSD_Diagnostic_SWC` | Pending | Not yet mapped to a SIL test case |