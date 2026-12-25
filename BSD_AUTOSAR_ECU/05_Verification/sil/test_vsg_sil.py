import csv
import io
import subprocess
from pathlib import Path
import pytest

RUNNER = Path(__file__).parent / "sil_runner_vsg.exe"  # on Linux remove .exe

SIGNAL_OK = 0
SIGNAL_FAIL = 1
TURN_OFF, TURN_LEFT, TURN_RIGHT = 0, 1, 2
GEAR_PARK, GEAR_REVERSE, GEAR_NEUTRAL, GEAR_DRIVE = 0, 1, 2, 3


def run_steps(*steps):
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


def test_vsg_tc01_speed_valid_boundaries():
    # Speed = 0 and 30000 must both be valid after 3 cycles
    rows = run_steps((0, 0, 0, 0), (0, 0, 0, 0), (0, 0, 0, 0), (30000, 0, 0, 0))
    assert rows[2]["speed_st"] == SIGNAL_OK and rows[2]["speed"] == pytest.approx(0.0)
    assert rows[3]["speed_st"] == SIGNAL_OK and rows[3]["speed"] == pytest.approx(300.0)


def test_vsg_tc02_speed_out_of_range():
    rows = run_steps((1000, 0, 0, 0), (1000, 0, 0, 0), (1000, 0, 0, 0), (30001, 0, 0, 0))
    assert rows[3]["speed_st"] == SIGNAL_FAIL
    assert rows[3]["speed"] == pytest.approx(0.0)


@pytest.mark.parametrize("raw,expected", [(0, TURN_OFF), (1, TURN_LEFT), (2, TURN_RIGHT)])
def test_vsg_tc03_turn_signal_valid(raw, expected):
    rows = run_steps((0, 0, raw, 0), (0, 0, raw, 0), (0, 0, raw, 0))
    assert rows[2]["turn_st"] == SIGNAL_OK
    assert rows[2]["turn"] == expected


def test_vsg_tc04_turn_signal_undefined():
    rows = run_steps((0, 0, 1, 0), (0, 0, 1, 0), (0, 0, 1, 0), (0, 0, 3, 0))
    assert rows[3]["turn_st"] == SIGNAL_FAIL
    assert rows[3]["turn"] == TURN_OFF


@pytest.mark.parametrize("raw,expected", [(0, GEAR_PARK), (1, GEAR_REVERSE), (2, GEAR_NEUTRAL), (3, GEAR_DRIVE)])
def test_vsg_tc05_gear_valid(raw, expected):
    rows = run_steps((0, 0, 0, raw), (0, 0, 0, raw), (0, 0, 0, raw))
    assert rows[2]["gear_st"] == SIGNAL_OK
    assert rows[2]["gear"] == expected


def test_vsg_tc06_gear_undefined():
    rows = run_steps((0, 0, 0, 3), (0, 0, 0, 3), (0, 0, 0, 3), (0, 0, 0, 4))
    assert rows[3]["gear_st"] == SIGNAL_FAIL
    assert rows[3]["gear"] == GEAR_PARK


def test_vsg_tc07_steering_valid_boundaries():
    rows = run_steps((0, -9000, 0, 0), (0, -9000, 0, 0), (0, -9000, 0, 0), (0, 9000, 0, 0))
    assert rows[2]["steer_st"] == SIGNAL_OK and rows[2]["steer"] == pytest.approx(-900.0)
    assert rows[3]["steer_st"] == SIGNAL_OK and rows[3]["steer"] == pytest.approx(900.0)


@pytest.mark.parametrize("raw", [-9001, 9001])
def test_vsg_tc08_steering_out_of_range(raw):
    rows = run_steps((0, 0, 0, 0), (0, 0, 0, 0), (0, 0, 0, 0), (0, raw, 0, 0))
    assert rows[3]["steer_st"] == SIGNAL_FAIL
    assert rows[3]["steer"] == pytest.approx(0.0)


def test_vsg_tc09_startup_failsafe_until_3_cycles():
    # VSG-FR-14 & VSG-FR-16: during cycles 1 & 2, status is FAIL so outputs MUST be failsafe
    rows = run_steps((5000, 1000, TURN_LEFT, GEAR_DRIVE), (5000, 1000, TURN_LEFT, GEAR_DRIVE))
    for r in rows:
        assert r["speed_st"] == SIGNAL_FAIL and r["speed"] == pytest.approx(0.0)
        assert r["steer_st"] == SIGNAL_FAIL and r["steer"] == pytest.approx(0.0)
        assert r["turn_st"] == SIGNAL_FAIL and r["turn"] == TURN_OFF
        assert r["gear_st"] == SIGNAL_FAIL and r["gear"] == GEAR_PARK


def test_vsg_tc10_signal_independence():
    rows = run_steps((5000, 100, 1, 3), (5000, 100, 1, 3), (5000, 100, 1, 3), (40000, 100, 1, 3))
    assert rows[3]["speed_st"] == SIGNAL_FAIL
    assert rows[3]["steer_st"] == SIGNAL_OK
    assert rows[3]["turn_st"] == SIGNAL_OK
    assert rows[3]["gear_st"] == SIGNAL_OK


def test_vsg_tc11_interrupted_recovery():
    rows = run_steps(
        (5000, 0, 0, 0),   # valid 1
        (5000, 0, 0, 0),   # valid 2
        (40000, 0, 0, 0),  # invalid -> reset
        (5000, 0, 0, 0),   # valid 1
        (5000, 0, 0, 0),   # valid 2
        (5000, 0, 0, 0),   # valid 3 -> OK!
    )
    assert rows[4]["speed_st"] == SIGNAL_FAIL
    assert rows[5]["speed_st"] == SIGNAL_OK