import csv
import io
import subprocess
from pathlib import Path

import pytest

RUNNER = Path(__file__).parent / "sil_runner_integration.exe"

# Enum constants (matching Rte_Type.h)
BSD_CLEAR = 0
BSD_WARNING = 1
BSD_ALERT = 2

LED_OFF = 0
LED_ON = 1

DIAG_PASSED = 0
DIAG_FAILED = 1

# Raw CAN defaults for nominal driving (no target in blind spot)
# dist: 0.01 m/LSB  | speed: 0.01 km/h/LSB | steer: 0.1 deg/LSB
# turn: 0=off, 1=L, 2=R | gear: 0..3 valid
NOMINAL = dict(
    dist_l=400,     # 4.00 m (outside 3.0 m zone)
    stat_l=0,       # OK
    dist_r=400,     # 4.00 m
    stat_r=0,       # OK
    speed_raw=5000, # 50.00 km/h
    steer_raw=0,    # 0.0 deg
    turn_raw=0,     # OFF
    gear_raw=2,     # Drive
)


def run_cycles(cycles: list[dict]) -> list[dict[str, int]]:
    """Feed a sequence of 20 ms raw CAN cycles to sil_runner_integration.exe."""
    lines = []
    for c in cycles:
        row = {**NOMINAL, **c}
        lines.append(
            f"{row['dist_l']},{row['stat_l']},{row['dist_r']},{row['stat_r']},"
            f"{row['speed_raw']},{row['steer_raw']},{row['turn_raw']},{row['gear_raw']}"
        )
    payload = "\n".join(lines) + "\n"

    proc = subprocess.run(
        [str(RUNNER)],
        input=payload,
        text=True,
        capture_output=True,
        check=True,
    )
    reader = csv.DictReader(io.StringIO(proc.stdout))
    return [{k: int(v) for k, v in r.items()} for r in reader]


def warm_up(n: int = 3, **overrides) -> list[dict]:
    """Generate n nominal cycles to pass 3-cycle startup qualification."""
    return [{**overrides} for _ in range(n)]


def test_int_tc01_startup_failsafe_then_qualify():
    """
    ISTQB Technique: State Transition Testing (ECU Startup)
    Cycles 1-2 must stay fail-safe (CLEAR, LED OFF) while RIN/VSG qualify.
    By cycle 3 with a left target at 2.00 m, BSD_WARNING + LED_L ON must activate.
    """
    out = run_cycles(warm_up(3, dist_l=200))

    assert out[0]["warn_l"] == BSD_CLEAR and out[0]["led_l"] == LED_OFF
    assert out[1]["warn_l"] == BSD_CLEAR and out[1]["led_l"] == LED_OFF
    assert out[2]["warn_l"] == BSD_WARNING and out[2]["led_l"] == LED_ON
    assert out[2]["warn_r"] == BSD_CLEAR and out[2]["led_r"] == LED_OFF


def test_int_tc02_end_to_end_warning_to_alert_and_back():
    """
    ISTQB Technique: State Transition Testing (Cross-SWC Data Flow)
    Verifies raw CAN -> VSG/RIN -> ALG -> WRN chain:
    Left target 2.00 m (WARNING) -> Turn Left (ALERT) -> Turn Off (WARNING).
    """
    cycles = warm_up(3) + [
        {"dist_l": 200, "turn_raw": 0},  # WARNING
        {"dist_l": 200, "turn_raw": 1},  # ALERT
        {"dist_l": 200, "turn_raw": 0},  # back to WARNING
    ]
    out = run_cycles(cycles)

    assert (out[3]["warn_l"], out[3]["led_l"]) == (BSD_WARNING, LED_ON)
    assert (out[4]["warn_l"], out[4]["led_l"]) == (BSD_ALERT, LED_ON)
    assert (out[5]["warn_l"], out[5]["led_l"]) == (BSD_WARNING, LED_ON)
    assert (out[4]["warn_r"], out[4]["led_r"]) == (BSD_CLEAR, LED_OFF)


def test_int_tc03_highway_speed_suppression():
    """
    ISTQB Technique: Boundary Value Analysis (Scaling Consistency VSG -> ALG -> WRN)
    Target at 1.50 m on right side:
      99.99 km/h (raw 9999)  -> WARNING + LED ON
      100.00 km/h (raw 10000) -> CLEAR   + LED OFF
    """
    cycles = warm_up(3) + [
        {"dist_r": 150, "speed_raw": 9999},
        {"dist_r": 150, "speed_raw": 10000},
    ]
    out = run_cycles(cycles)

    assert (out[3]["warn_r"], out[3]["led_r"]) == (BSD_WARNING, LED_ON)
    assert (out[4]["warn_r"], out[4]["led_r"]) == (BSD_CLEAR, LED_OFF)


def test_int_tc04_radar_timeout_propagates_to_wrn_and_dia():
    """
    ISTQB Technique: Fault Injection / Negative Testing (Cross-SWC Fault Propagation)
    Left radar CAN timeout (dist=0xFFFF, stat=0xFF) must simultaneously:
      1. Force left warning to CLEAR & LED OFF
      2. Keep right channel working independently
      3. Report Radar Left diagnostic event FAILED while others stay PASSED
    """
    cycles = warm_up(3) + [
        {"dist_l": 0xFFFF, "stat_l": 0xFF, "dist_r": 200},
    ]
    out = run_cycles(cycles)
    fault = out[3]

    assert (fault["warn_l"], fault["led_l"]) == (BSD_CLEAR, LED_OFF)
    assert (fault["warn_r"], fault["led_r"]) == (BSD_WARNING, LED_ON)
    assert fault["d_rl"] == DIAG_FAILED
    assert fault["d_rr"] == DIAG_PASSED
    assert fault["d_spd"] == DIAG_PASSED


def test_int_tc05_fault_recovery_after_3_valid_cycles():
    """
    ISTQB Technique: State Transition Testing (Fault -> 3-Cycle Recovery)
    After a left radar fault, 3 consecutive valid samples with dist_l=2.00 m
    must restore WARNING/LED_L ON and reset d_rl back to DIAG_PASSED.
    """
    cycles = warm_up(3) + [
        {"dist_l": 0xFFFF, "stat_l": 0xFF},  # cycle 3: fault
        {"dist_l": 200, "stat_l": 0},        # cycle 4: recovery 1/3
        {"dist_l": 200, "stat_l": 0},        # cycle 5: recovery 2/3
        {"dist_l": 200, "stat_l": 0},        # cycle 6: recovery 3/3 -> recovered
    ]
    out = run_cycles(cycles)

    assert out[3]["d_rl"] == DIAG_FAILED
    assert out[6]["warn_l"] == BSD_WARNING
    assert out[6]["led_l"] == LED_ON
    assert out[6]["d_rl"] == DIAG_PASSED


def test_int_tc06_speed_timeout_forces_all_clear_and_diag_fail():
    """
    ISTQB Technique: Fault Injection / Negative Testing (Global Safety Interlock)
    Invalid/timeout Vehicle Speed with valid targets on both sides must force
    both warnings to CLEAR, both LEDs OFF, and flag d_spd as DIAG_FAILED.
    """
    cycles = warm_up(3) + [
        {"dist_l": 200, "dist_r": 200, "speed_raw": 0xFFFF},
    ]
    out = run_cycles(cycles)
    fault = out[3]

    assert (fault["warn_l"], fault["led_l"]) == (BSD_CLEAR, LED_OFF)
    assert (fault["warn_r"], fault["led_r"]) == (BSD_CLEAR, LED_OFF)
    assert fault["d_spd"] == DIAG_FAILED
    assert fault["d_rl"] == DIAG_PASSED
    assert fault["d_rr"] == DIAG_PASSED

def test_int_tc07_opposite_turn_signal_does_not_escalate_to_alert():
    """
    ISTQB Technique: Decision Table / Equivalence Partitioning (Cross-Side Safety)
    Closes same-side coverage gap:
      - Left target (2.00 m) + Right turn signal  -> Left stays WARNING, Right stays CLEAR
      - Right target (2.00 m) + Left turn signal  -> Right stays WARNING, Left stays CLEAR
      - Both targets in WARNING + Left turn       -> Left ALERT, Right WARNING
      - Both targets in WARNING + Right turn      -> Right ALERT, Left WARNING
    """
    cycles = warm_up(3) + [
        {"dist_l": 200, "dist_r": 400, "turn_raw": 2},  # out[3]: Left obj + Right turn
        {"dist_l": 400, "dist_r": 200, "turn_raw": 1},  # out[4]: Right obj + Left turn
        {"dist_l": 200, "dist_r": 200, "turn_raw": 0},  # out[5]: Both enter WARNING
        {"dist_l": 200, "dist_r": 200, "turn_raw": 1},  # out[6]: Both obj + Left turn
        {"dist_l": 200, "dist_r": 200, "turn_raw": 2},  # out[7]: Both obj + Right turn
    ]
    out = run_cycles(cycles)

    # Case 1: Left target + Right indicator -> no escalation to ALERT
    assert (out[3]["warn_l"], out[3]["led_l"]) == (BSD_WARNING, LED_ON)
    assert (out[3]["warn_r"], out[3]["led_r"]) == (BSD_CLEAR, LED_OFF)

    # Case 2: Right target + Left indicator -> no escalation to ALERT
    assert (out[4]["warn_r"], out[4]["led_r"]) == (BSD_WARNING, LED_ON)
    assert (out[4]["warn_l"], out[4]["led_l"]) == (BSD_CLEAR, LED_OFF)

    # Case 3: Establish WARNING on both sides first
    assert (out[5]["warn_l"], out[5]["led_l"]) == (BSD_WARNING, LED_ON)
    assert (out[5]["warn_r"], out[5]["led_r"]) == (BSD_WARNING, LED_ON)

    # Case 4: Both targets + Left indicator -> ONLY Left escalates
    assert (out[6]["warn_l"], out[6]["led_l"]) == (BSD_ALERT, LED_ON)
    assert (out[6]["warn_r"], out[6]["led_r"]) == (BSD_WARNING, LED_ON)

    # Case 5: Both targets + Right indicator -> ONLY Right escalates
    assert (out[7]["warn_l"], out[7]["led_l"]) == (BSD_WARNING, LED_ON)
    assert (out[7]["warn_r"], out[7]["led_r"]) == (BSD_ALERT, LED_ON)