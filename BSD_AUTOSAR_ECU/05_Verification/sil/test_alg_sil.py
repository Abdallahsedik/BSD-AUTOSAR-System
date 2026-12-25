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


@pytest.mark.parametrize("dist", [3.0, 3.5])
def test_alg_tc01_distance_at_or_above_threshold_clear(dist):
    r = run_steps((dist, RADAR_OK, dist, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_CLEAR
    assert r["state_r"] == BSD_CLEAR


def test_alg_tc02_distance_below_threshold_warning():
    r = run_steps((2.99, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_WARNING
    assert r["state_r"] == BSD_CLEAR


def test_alg_tc03_warning_to_alert_with_same_side_turn_signal():
    rows = run_steps(
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
    )
    assert rows[0]["state_l"] == BSD_WARNING and rows[0]["state_r"] == BSD_CLEAR
    assert rows[1]["state_l"] == BSD_ALERT and rows[1]["state_r"] == BSD_CLEAR


def test_alg_tc04_alert_to_warning_when_turn_signal_off():
    rows = run_steps(
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
    )
    assert rows[1]["state_l"] == BSD_ALERT
    assert rows[2]["state_l"] == BSD_WARNING


def test_alg_tc05_alert_to_clear_when_distance_reaches_3m():
    rows = run_steps(
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (2.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
        (3.0, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_OK),
    )
    assert rows[1]["state_l"] == BSD_ALERT
    assert rows[2]["state_l"] == BSD_CLEAR


def test_alg_tc06_highway_suppression_at_100kmh():
    r = run_steps((1.5, RADAR_OK, 1.5, RADAR_OK, 100.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_CLEAR
    assert r["state_r"] == BSD_CLEAR


def test_alg_tc07_speed_status_fail_forces_clear():
    r = run_steps((1.5, RADAR_OK, 1.5, RADAR_OK, 50.0, SIGNAL_FAIL, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_CLEAR
    assert r["state_r"] == BSD_CLEAR


def test_alg_tc08_left_radar_fail_right_still_warns():
    r = run_steps((1.5, RADAR_FAIL, 1.5, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK))[0]
    assert r["state_l"] == BSD_CLEAR
    assert r["state_r"] == BSD_WARNING


def test_alg_tc09_turn_signal_fail_stays_warning_no_alert():
    rows = run_steps(
        (1.5, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_OFF, SIGNAL_OK),
        (1.5, RADAR_OK, 5.0, RADAR_OK, 50.0, SIGNAL_OK, TURN_LEFT, SIGNAL_FAIL),
    )
    assert rows[1]["state_l"] == BSD_WARNING
    assert rows[1]["state_r"] == BSD_CLEAR
