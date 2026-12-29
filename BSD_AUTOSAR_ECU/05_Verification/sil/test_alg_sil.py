import csv
import io
import subprocess
from pathlib import Path
import pytest

RUNNER = Path(__file__).parent / "sil_runner_alg.exe"

RADAR_OK, RADAR_FAIL = 0, 1
SIGNAL_OK, SIGNAL_FAIL = 0, 1
TURN_OFF, TURN_LEFT, TURN_RIGHT = 0, 1, 2
BSD_CLEAR, BSD_WARNING, BSD_ALERT = 0, 1, 2


def run_steps(*steps):
    """Execute sil_runner_alg.exe for one or more 8-tuple input steps and return parsed CSV rows."""
    args = [",".join(str(v) for v in s) for s in steps]
    res = subprocess.run([str(RUNNER), *args], capture_output=True, text=True, check=True)
    reader = csv.DictReader(io.StringIO(res.stdout))
    return [
        {
            "step": int(r["step"]),
            "state_l": int(r["state_l"]),
            "state_r": int(r["state_r"]),
        }
        for r in reader
    ]


# ==============================================================================
# 1. Boundary Value Analysis (3-Value BVA) & Equivalence Partitioning
# ==============================================================================

@pytest.mark.parametrize(
    "dist, expected",
    [
        (2.99, BSD_WARNING),
        (3.0, BSD_CLEAR),
        (3.01, BSD_CLEAR),
    ],
)
def test_alg_tc01_distance_3value_bva(dist, expected):
    """ALG-TC-01 | Technique: 3-Value BVA | Trace: ALG-FR-04, ALG-FR-05.

    Verify left-side distance boundary around BSD_WARN_DISTANCE_M (3.0 m):
    2.99 m -> BSD_WARNING, 3.0 m -> BSD_CLEAR, 3.01 m -> BSD_CLEAR.
    Right side stays clear at 5.0 m.
    """
    r = run_steps((dist, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == expected
    assert r["state_r"] == BSD_CLEAR


@pytest.mark.parametrize(
    "speed, expected",
    [
        (99.99, BSD_WARNING),
        (100.0, BSD_CLEAR),
        (100.01, BSD_CLEAR),
    ],
)
def test_alg_tc02_speed_3value_bva(speed, expected):
    """ALG-TC-02 | Technique: 3-Value BVA | Trace: ALG-FR-04, ALG-FR-08.

    Verify highway suppression boundary around VSPD_SUPPRESSION_THRESHOLD (100.0 km/h):
    99.99 km/h -> BSD_WARNING, 100.0 km/h -> BSD_CLEAR, 100.01 km/h -> BSD_CLEAR
    on both sides with valid objects at 1.5 m.
    """
    r = run_steps((1.5, RADAR_OK, 1.5, RADAR_OK, speed, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == expected
    assert r["state_r"] == expected


# ==============================================================================
# 2. State Transition Testing (CLEAR <-> WARNING <-> ALERT)
# ==============================================================================

def test_alg_tc03_warning_to_alert_left_side():
    """ALG-TC-03 | Technique: State Transition | Trace: ALG-FR-02, ALG-FR-06.

    Verify left side transitions from BSD_WARNING to BSD_ALERT when TURN_LEFT
    is active and valid, while right side remains independently BSD_CLEAR.
    """
    rows = run_steps(
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
    )
    assert rows[0]["state_l"] == BSD_WARNING and rows[0]["state_r"] == BSD_CLEAR
    assert rows[1]["state_l"] == BSD_ALERT and rows[1]["state_r"] == BSD_CLEAR


def test_alg_tc04_warning_to_alert_right_side():
    """ALG-TC-04 | Technique: State Transition | Trace: ALG-FR-02, ALG-FR-06.

    Verify right side transitions from BSD_WARNING to BSD_ALERT when TURN_RIGHT
    is active and valid, while left side remains independently BSD_CLEAR.
    """
    rows = run_steps(
        (5.0, RADAR_OK, 2.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (5.0, RADAR_OK, 2.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_RIGHT, SIGNAL_OK),
    )
    assert rows[0]["state_l"] == BSD_CLEAR and rows[0]["state_r"] == BSD_WARNING
    assert rows[1]["state_l"] == BSD_CLEAR and rows[1]["state_r"] == BSD_ALERT


def test_alg_tc05_alert_to_warning_when_turn_signal_off():
    """ALG-TC-05 | Technique: State Transition | Trace: ALG-FR-07.

    Verify left side transitions from BSD_ALERT back to BSD_WARNING when
    TURN_LEFT is deactivated while the object remains below 3.0 m.
    """
    rows = run_steps(
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
    )
    assert rows[1]["state_l"] == BSD_ALERT
    assert rows[2]["state_l"] == BSD_WARNING


def test_alg_tc06_alert_to_clear_when_distance_reaches_3m():
    """ALG-TC-06 | Technique: State Transition | Trace: ALG-FR-05.

    Verify left side transitions from BSD_ALERT directly to BSD_CLEAR when
    distance reaches the 3.0 m threshold even while TURN_LEFT remains active.
    """
    rows = run_steps(
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
        (3.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
    )
    assert rows[1]["state_l"] == BSD_ALERT
    assert rows[2]["state_l"] == BSD_CLEAR


@pytest.mark.parametrize(
    "dist_l, dist_r, turn_sig, exp_l, exp_r",
    [
        (5.0, 2.0, TURN_LEFT,  BSD_CLEAR,   BSD_WARNING),  # Right obj + Left turn
        (2.0, 5.0, TURN_RIGHT, BSD_WARNING, BSD_CLEAR),    # Left obj  + Right turn
    ],
)
def test_alg_tc10_cross_side_turn_signal_stays_warning(dist_l, dist_r, turn_sig, exp_l, exp_r):
    """ALG-TC-10 | Technique: State Transition (Negative) | Trace: ALG-FR-02, ALG-FR-06.

    Verify cross-side turn signal independence in both directions:
    activating the opposite turn signal keeps the active side in BSD_WARNING
    (must not escalate to BSD_ALERT) while the clear side remains BSD_CLEAR.
    """
    rows = run_steps(
        (dist_l, RADAR_OK, dist_r, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (dist_l, RADAR_OK, dist_r, RADAR_OK, 50.0, SIGNAL_OK, turn_sig, SIGNAL_OK),
    )
    assert rows[0]["state_l"] == exp_l and rows[0]["state_r"] == exp_r
    assert rows[1]["state_l"] == exp_l and rows[1]["state_r"] == exp_r
# ==============================================================================
# 3. Fault Injection / Fail-Safe Testing
# ==============================================================================

def test_alg_tc07_speed_status_fail_forces_clear():
    """ALG-TC-07 | Technique: Fault Injection | Trace: ALG-FR-09.

    Verify fail-safe behavior: Speed_Status == SIGNAL_FAIL forces both sides
    to BSD_CLEAR even when valid objects are at 1.5 m.
    """
    r = run_steps((1.5, RADAR_OK, 1.5, RADAR_OK, 50.0, SIGNAL_FAIL, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_CLEAR
    assert r["state_r"] == BSD_CLEAR


def test_alg_tc08_left_radar_fail_right_still_warns():
    """ALG-TC-08 | Technique: Fault Injection | Trace: ALG-FR-02, ALG-FR-03.

    Verify side independence during sensor failure: Left RADAR_FAIL forces
    left side to BSD_CLEAR while right side still detects and outputs BSD_WARNING.
    """
    r = run_steps((1.5, RADAR_FAIL, 1.5, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_CLEAR
    assert r["state_r"] == BSD_WARNING


def test_alg_tc09_turn_signal_fail_stays_warning_no_alert():
    """ALG-TC-09 | Technique: Fault Injection | Trace: ALG-FR-12.

    Verify fail-safe handling for invalid turn signal: TurnSignal_Status == SIGNAL_FAIL
    treats turn signal as TURN_OFF so left side stays BSD_WARNING instead of BSD_ALERT.
    """
    rows = run_steps(
        (1.5, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (1.5, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_FAIL),
    )
    assert rows[1]["state_l"] == BSD_WARNING
    assert rows[1]["state_r"] == BSD_CLEAR


def test_alg_tc11_right_radar_fail_left_still_warns():
    """ALG-TC-11 | Technique: Fault Injection | Trace: ALG-FR-02, ALG-FR-03.

    Verify side independence during sensor failure: Right RADAR_FAIL with distance
    below 3.0 m forces right side to BSD_CLEAR while left side still outputs BSD_WARNING.
    """
    r = run_steps((1.5, RADAR_OK, 1.5, RADAR_FAIL, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_WARNING
    assert r["state_r"] == BSD_CLEAR


def test_alg_tc12_right_turn_signal_fail_stays_warning_no_alert():
    """ALG-TC-12 | Technique: Fault Injection | Trace: ALG-FR-12.

    Verify fail-safe handling for invalid turn signal on the right side:
    TurnSignal_Status == SIGNAL_FAIL with TURN_RIGHT keeps right side in BSD_WARNING
    instead of escalating to BSD_ALERT.
    """
    rows = run_steps(
        (5.0, RADAR_OK, 1.5, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (5.0, RADAR_OK, 1.5, RADAR_OK, 50.0, SIGNAL_OK, TURN_RIGHT, SIGNAL_FAIL),
    )
    assert rows[1]["state_l"] == BSD_CLEAR
    assert rows[1]["state_r"] == BSD_WARNING