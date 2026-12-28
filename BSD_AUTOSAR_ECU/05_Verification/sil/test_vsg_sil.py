import csv
import io
import subprocess
from pathlib import Path
import pytest

RUNNER = Path(__file__).parent / "sil_runner_vsg.exe"  

SIGNAL_OK = 0
SIGNAL_FAIL = 1
TURN_OFF, TURN_LEFT, TURN_RIGHT = 0, 1, 2
GEAR_PARK, GEAR_REVERSE, GEAR_NEUTRAL, GEAR_DRIVE = 0, 1, 2, 3


def run_steps(*steps):
    """Execute sil_runner_vsg.exe for one or more 4-tuple raw input steps and return parsed CSV rows."""
    args = [f"{s[0]},{s[1]},{s[2]},{s[3]}" for s in steps]
    res = subprocess.run([str(RUNNER), *args], capture_output=True, text=True, check=True)
    reader = csv.DictReader(io.StringIO(res.stdout))
    return [
        {
            "step": int(r["step"]),
            "speed": float(r["speed"]),
            "speed_st": int(r["speed_st"]),
            "steer": float(r["steer"]),
            "steer_st": int(r["steer_st"]),
            "turn": int(r["turn"]),
            "turn_st": int(r["turn_st"]),
            "gear": int(r["gear"]),
            "gear_st": int(r["gear_st"]),
        }
        for r in reader
    ]


# ==============================================================================
# 1. Boundary Value Analysis (3-Value BVA)
# ==============================================================================

@pytest.mark.parametrize(
    "raw, expected_st, expected_val",
    [
        (0, SIGNAL_OK, 0.0),          # lower valid boundary (uint16 cannot be -1)
        (1, SIGNAL_OK, 0.01),         # just above lower boundary
        (29999, SIGNAL_OK, 299.99),   # just below upper boundary
        (30000, SIGNAL_OK, 300.0),    # upper valid boundary
        (30001, SIGNAL_FAIL, 0.0),    # just above upper boundary (invalid)
    ],
)
def test_vsg_tc01_speed_3value_bva(raw, expected_st, expected_val):
    """VSG-TC-01 | Technique: 3-Value BVA | Trace: VSG-FR-06, VSG-FR-07, VSG-FR-14.

    Verify Vehicle_Speed_Raw boundaries around [0, 30000] (uint16, so no -1):
    valid values scale by 0.01 after 3 consecutive valid cycles; 30001 triggers
    SIGNAL_FAIL with fail-safe output 0.0 km/h.
    """
    if expected_st == SIGNAL_OK:
        rows = run_steps((raw, 0, 0, 0), (raw, 0, 0, 0), (raw, 0, 0, 0))
        r = rows[2]
    else:
        # Warm up to SIGNAL_OK first, then inject out-of-range value
        rows = run_steps((1000, 0, 0, 0), (1000, 0, 0, 0), (1000, 0, 0, 0), (raw, 0, 0, 0))
        r = rows[3]
    assert r["speed_st"] == expected_st
    assert r["speed"] == pytest.approx(expected_val)


@pytest.mark.parametrize(
    "raw, expected_st, expected_val",
    [
        (-9001, SIGNAL_FAIL, 0.0),    # just below lower boundary (invalid)
        (-9000, SIGNAL_OK, -900.0),   # lower valid boundary
        (-8999, SIGNAL_OK, -899.9),   # just above lower boundary
        (8999, SIGNAL_OK, 899.9),     # just below upper boundary
        (9000, SIGNAL_OK, 900.0),     # upper valid boundary
        (9001, SIGNAL_FAIL, 0.0),     # just above upper boundary (invalid)
    ],
)
def test_vsg_tc02_steering_3value_bva(raw, expected_st, expected_val):
    """VSG-TC-02 | Technique: 3-Value BVA | Trace: VSG-FR-08, VSG-FR-09, VSG-FR-14.

    Verify Raw_steering boundaries around [-9000, 9000] (sint16):
    valid values scale by 0.1 deg after 3 consecutive valid cycles; -9001 and
    9001 trigger SIGNAL_FAIL with fail-safe output 0.0 deg.
    """
    if expected_st == SIGNAL_OK:
        rows = run_steps((0, raw, 0, 0), (0, raw, 0, 0), (0, raw, 0, 0))
        r = rows[2]
    else:
        rows = run_steps((0, 0, 0, 0), (0, 0, 0, 0), (0, 0, 0, 0), (0, raw, 0, 0))
        r = rows[3]
    assert r["steer_st"] == expected_st
    assert r["steer"] == pytest.approx(expected_val)


# ==============================================================================
# 2. Equivalence Partitioning & Negative Testing (Decoding & CAN Timeout)
# ==============================================================================

@pytest.mark.parametrize("raw, expected", [(0, TURN_OFF), (1, TURN_LEFT), (2, TURN_RIGHT)])
def test_vsg_tc03_turn_signal_valid(raw, expected):
    """VSG-TC-03 | Technique: Equivalence Partitioning | Trace: VSG-FR-10.

    Verify valid Raw_turn_sig decoding (0=TURN_OFF, 1=TURN_LEFT, 2=TURN_RIGHT)
    after 3 consecutive valid cycles.
    """
    rows = run_steps((0, 0, raw, 0), (0, 0, raw, 0), (0, 0, raw, 0))
    assert rows[2]["turn_st"] == SIGNAL_OK
    assert rows[2]["turn"] == expected


@pytest.mark.parametrize("raw", [3, 0xFF])
def test_vsg_tc04_turn_signal_undefined_and_timeout(raw):
    """VSG-TC-04 | Technique: Negative Testing / Fault Injection | Trace: VSG-FR-11, VSG-FR-14, VSG-FR-15.

    Verify undefined code (3) and Com timeout replacement value (0xFF / 255)
    for Raw_turn_sig force SIGNAL_FAIL with fail-safe output TURN_OFF.
    """
    rows = run_steps((0, 0, 1, 0), (0, 0, 1, 0), (0, 0, 1, 0), (0, 0, raw, 0))
    assert rows[3]["turn_st"] == SIGNAL_FAIL
    assert rows[3]["turn"] == TURN_OFF


@pytest.mark.parametrize(
    "raw, expected",
    [(0, GEAR_PARK), (1, GEAR_REVERSE), (2, GEAR_NEUTRAL), (3, GEAR_DRIVE)],
)
def test_vsg_tc05_gear_valid(raw, expected):
    """VSG-TC-05 | Technique: Equivalence Partitioning | Trace: VSG-FR-12.

    Verify valid Gear_Raw decoding (0=PARK, 1=REVERSE, 2=NEUTRAL, 3=DRIVE)
    after 3 consecutive valid cycles.
    """
    rows = run_steps((0, 0, 0, raw), (0, 0, 0, raw), (0, 0, 0, raw))
    assert rows[2]["gear_st"] == SIGNAL_OK
    assert rows[2]["gear"] == expected


@pytest.mark.parametrize("raw", [4, 0xFF])
def test_vsg_tc06_gear_undefined_and_timeout(raw):
    """VSG-TC-06 | Technique: Negative Testing / Fault Injection | Trace: VSG-FR-13, VSG-FR-14, VSG-FR-15.

    Verify undefined code (4) and Com timeout replacement value (0xFF / 255)
    for Gear_Raw force SIGNAL_FAIL with fail-safe output GEAR_PARK.
    """
    rows = run_steps((0, 0, 0, 3), (0, 0, 0, 3), (0, 0, 0, 3), (0, 0, 0, raw))
    assert rows[3]["gear_st"] == SIGNAL_FAIL
    assert rows[3]["gear"] == GEAR_PARK


def test_vsg_tc07_speed_timeout_value():
    """VSG-TC-07 | Technique: Fault Injection | Trace: VSG-FR-07, VSG-FR-14, VSG-FR-15.

    Verify Com timeout replacement value (0xFFFF / 65535) for Vehicle_Speed_Raw
    forces SIGNAL_FAIL with fail-safe output 0.0 km/h.
    """
    rows = run_steps((5000, 0, 0, 0), (5000, 0, 0, 0), (5000, 0, 0, 0), (0xFFFF, 0, 0, 0))
    assert rows[3]["speed_st"] == SIGNAL_FAIL
    assert rows[3]["speed"] == pytest.approx(0.0)


# ==============================================================================
# 3. State Transition Testing (Startup & Recovery Counter)
# ==============================================================================

def test_vsg_tc08_startup_failsafe_until_3_cycles():
    """VSG-TC-08 | Technique: State Transition (Startup) | Trace: VSG-FR-14, VSG-FR-16.

    Verify all 4 signals initialize to SIGNAL_FAIL and output their fail-safe
    values during startup cycles 1 and 2 before VSG_RECOVERY_CNT (3) is reached.
    """
    rows = run_steps(
        (5000, 1000, TURN_LEFT, GEAR_DRIVE),
        (5000, 1000, TURN_LEFT, GEAR_DRIVE),
    )
    for r in rows:
        assert r["speed_st"] == SIGNAL_FAIL and r["speed"] == pytest.approx(0.0)
        assert r["steer_st"] == SIGNAL_FAIL and r["steer"] == pytest.approx(0.0)
        assert r["turn_st"] == SIGNAL_FAIL and r["turn"] == TURN_OFF
        assert r["gear_st"] == SIGNAL_FAIL and r["gear"] == GEAR_PARK


def test_vsg_tc09_interrupted_recovery():
    """VSG-TC-09 | Technique: State Transition (Reset) | Trace: VSG-FR-16, VSG-FR-17.

    Verify an invalid sample during recovery resets the recovery counter to 0,
    requiring 3 new consecutive valid samples to transition to SIGNAL_OK.
    """
    rows = run_steps(
        (5000, 0, 0, 0),   # valid 1
        (5000, 0, 0, 0),   # valid 2
        (40000, 0, 0, 0),  # invalid -> reset counter
        (5000, 0, 0, 0),   # valid 1
        (5000, 0, 0, 0),   # valid 2
        (5000, 0, 0, 0),   # valid 3 -> SIGNAL_OK
    )
    assert rows[4]["speed_st"] == SIGNAL_FAIL
    assert rows[5]["speed_st"] == SIGNAL_OK


# ==============================================================================
# 4. Fault Injection & Signal Independence
# ==============================================================================

def test_vsg_tc10_signal_independence():
    """VSG-TC-10 | Technique: Fault Injection | Trace: VSG-FR-05.

    Verify signal independence: failing Vehicle_Speed_Raw (40000) sets only
    speed_st to SIGNAL_FAIL while steering, turn signal, and gear stay SIGNAL_OK.
    """
    rows = run_steps(
        (5000, 100, 1, 3),
        (5000, 100, 1, 3),
        (5000, 100, 1, 3),
        (40000, 100, 1, 3),
    )
    assert rows[3]["speed_st"] == SIGNAL_FAIL
    assert rows[3]["steer_st"] == SIGNAL_OK
    assert rows[3]["turn_st"] == SIGNAL_OK
    assert rows[3]["gear_st"] == SIGNAL_OK