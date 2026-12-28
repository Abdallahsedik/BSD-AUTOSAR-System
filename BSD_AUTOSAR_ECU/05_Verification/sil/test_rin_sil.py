import csv
import io
import subprocess
from pathlib import Path
import pytest

RUNNER = Path(__file__).parent / "sil_runner_rin.exe"

RADAR_OK = 0
RADAR_FAIL = 1
FAILSAFE_M = 10.0


def run_steps(*steps):
    """Execute sil_runner_rin.exe for one or more (distL, stL, distR, stR) steps and return parsed CSV rows."""
    args = [f"{s[0]},{s[1]},{s[2]},{s[3]}" for s in steps]
    res = subprocess.run([str(RUNNER), *args], capture_output=True, text=True, check=True)
    reader = csv.DictReader(io.StringIO(res.stdout))
    return [
        {
            "step": int(r["step"]),
            "dist_l": float(r["dist_l"]),
            "st_l": int(r["st_l"]),
            "dist_r": float(r["dist_r"]),
            "st_r": int(r["st_r"]),
        }
        for r in reader
    ]


# ==============================================================================
# 1. State Transition Testing (Startup Qualification & Recovery Counter)
# ==============================================================================

def test_rin_tc01_startup_3_cycle_qualification():
    """RIN-TC-01 | Technique: State Transition (Startup) | Trace: RIN-FR-06, RIN-FR-07, RIN-FR-09.

    Verify both channels initialize to RADAR_FAIL with fail-safe distance 10.0 m
    during startup cycles 1 and 2, then transition to RADAR_OK with scaled
    distances (1.0 m, 1.5 m) on cycle 3.
    """
    rows = run_steps((100, 0, 150, 0), (100, 0, 150, 0), (100, 0, 150, 0))
    for r in rows[:2]:
        assert r["st_l"] == RADAR_FAIL and r["dist_l"] == pytest.approx(FAILSAFE_M)
        assert r["st_r"] == RADAR_FAIL and r["dist_r"] == pytest.approx(FAILSAFE_M)
    assert rows[2]["st_l"] == RADAR_OK and rows[2]["dist_l"] == pytest.approx(1.0)
    assert rows[2]["st_r"] == RADAR_OK and rows[2]["dist_r"] == pytest.approx(1.5)


def test_rin_tc05_fault_recovery_3_valid_samples():
    """RIN-TC-05 | Technique: State Transition (Recovery) | Trace: RIN-FR-06, RIN-FR-07.

    Verify after a fault, 2 consecutive valid samples keep status RADAR_FAIL
    and the 3rd consecutive valid sample restores RADAR_OK with scaled output.
    """
    rows = run_steps(
        (49, 0, 49, 0),
        (200, 0, 200, 0),
        (200, 0, 200, 0),
        (200, 0, 200, 0),
    )
    assert rows[1]["st_l"] == RADAR_FAIL and rows[2]["st_l"] == RADAR_FAIL
    assert rows[3]["st_l"] == RADAR_OK and rows[3]["dist_l"] == pytest.approx(2.0)
    assert rows[3]["st_r"] == RADAR_OK and rows[3]["dist_r"] == pytest.approx(2.0)


def test_rin_tc06_interrupted_recovery():
    """RIN-TC-06 | Technique: State Transition (Reset) | Trace: RIN-FR-06, RIN-FR-10.

    Verify an invalid sample during recovery resets the recovery counter to 0,
    requiring 3 new consecutive valid samples to transition to RADAR_OK.
    """
    rows = run_steps(
        (200, 0, 200, 0),  # valid 1
        (200, 0, 200, 0),  # valid 2
        (501, 0, 501, 0),  # invalid -> reset counter
        (200, 0, 200, 0),  # valid 1
        (200, 0, 200, 0),  # valid 2
        (200, 0, 200, 0),  # valid 3 -> RADAR_OK
    )
    assert rows[4]["st_l"] == RADAR_FAIL
    assert rows[5]["st_l"] == RADAR_OK and rows[5]["dist_l"] == pytest.approx(2.0)


# ==============================================================================
# 2. Boundary Value Analysis (3-Value BVA for Distance_Raw [50, 500])
# ==============================================================================

@pytest.mark.parametrize(
    "raw_dist, expected_st, expected_m",
    [
        (49,  RADAR_FAIL, FAILSAFE_M),   # just below lower boundary (invalid)
        (50,  RADAR_OK,   0.50),         # lower valid boundary
        (51,  RADAR_OK,   0.51),         # just above lower boundary
        (499, RADAR_OK,   4.99),         # just below upper boundary
        (500, RADAR_OK,   5.00),         # upper valid boundary
        (501, RADAR_FAIL, FAILSAFE_M),   # just above upper boundary (invalid)
    ],
)
def test_rin_tc02_distance_3value_bva(raw_dist, expected_st, expected_m):
    """RIN-TC-02 | Technique: 3-Value BVA | Trace: RIN-FR-03, RIN-FR-05, RIN-FR-07, RIN-FR-08.

    Verify Left Distance_Raw 3-value boundaries around [50, 500]:
    50..500 scale by 0.01 m after 3 valid cycles; 49 and 501 trigger RADAR_FAIL
    with fail-safe 10.0 m while the Right channel stays RADAR_OK (1.0 m).
    """
    if expected_st == RADAR_OK:
        rows = run_steps((raw_dist, 0, 100, 0), (raw_dist, 0, 100, 0), (raw_dist, 0, 100, 0))
        r = rows[2]
    else:
        rows = run_steps(
            (100, 0, 100, 0),
            (100, 0, 100, 0),
            (100, 0, 100, 0),
            (raw_dist, 0, 100, 0),
        )
        r = rows[3]
    assert r["st_l"] == expected_st and r["dist_l"] == pytest.approx(expected_m)
    assert r["st_r"] == RADAR_OK and r["dist_r"] == pytest.approx(1.0)


# ==============================================================================
# 3. Fault Injection, Negative Testing & Com Timeout Values
# ==============================================================================

@pytest.mark.parametrize("raw_status", [1, 0xFF])
def test_rin_tc03_invalid_sensor_status_and_timeout(raw_status):
    """RIN-TC-03 | Technique: Fault Injection / Negative | Trace: RIN-FR-03, RIN-FR-04, RIN-FR-08.

    Verify non-zero sensor status (0x01) and max/timeout value (0xFF) on Left
    trigger RADAR_FAIL with fail-safe 10.0 m without affecting Right.
    """
    rows = run_steps(
        (100, 0, 100, 0),
        (100, 0, 100, 0),
        (100, 0, 100, 0),
        (100, raw_status, 100, 0),
    )
    assert rows[3]["st_l"] == RADAR_FAIL and rows[3]["dist_l"] == pytest.approx(FAILSAFE_M)
    assert rows[3]["st_r"] == RADAR_OK and rows[3]["dist_r"] == pytest.approx(1.0)


def test_rin_tc04_distance_timeout_max_uint16():
    """RIN-TC-04 | Technique: Fault Injection | Trace: RIN-FR-05, RIN-FR-08.

    Verify Com invalid/timeout replacement value (0xFFFF / 65535) for Left
    Distance_Raw triggers RADAR_FAIL with fail-safe 10.0 m without affecting Right.
    """
    rows = run_steps(
        (100, 0, 100, 0),
        (100, 0, 100, 0),
        (100, 0, 100, 0),
        (0xFFFF, 0, 100, 0),
    )
    assert rows[3]["st_l"] == RADAR_FAIL and rows[3]["dist_l"] == pytest.approx(FAILSAFE_M)
    assert rows[3]["st_r"] == RADAR_OK and rows[3]["dist_r"] == pytest.approx(1.0)


def test_rin_tc07_right_channel_fail_independent():
    """RIN-TC-07 | Technique: Fault Injection & Independence | Trace: RIN-FR-03, RIN-FR-04, RIN-FR-08.

    Verify Right channel independence: injecting a fault (Distance=501, Status=0x01)
    on Right sets only st_r to RADAR_FAIL (10.0 m) while Left remains RADAR_OK (1.0 m).
    """
    rows = run_steps(
        (100, 0, 100, 0),
        (100, 0, 100, 0),
        (100, 0, 100, 0),
        (100, 0, 501, 1),
    )
    assert rows[3]["st_l"] == RADAR_OK and rows[3]["dist_l"] == pytest.approx(1.0)
    assert rows[3]["st_r"] == RADAR_FAIL and rows[3]["dist_r"] == pytest.approx(FAILSAFE_M)