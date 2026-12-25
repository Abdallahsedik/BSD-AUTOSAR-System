import csv
import io
import subprocess
from pathlib import Path
import pytest

RUNNER = Path(__file__).parent / "sil_runner_rin.exe"

RADAR_OK = 0
RADAR_FAIL = 1


def run_steps(*steps):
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


def test_rin_tc01_startup_3_cycle_qualification():
    rows = run_steps((100, 0, 150, 0), (100, 0, 150, 0), (100, 0, 150, 0))
    for r in rows[:2]:
        assert r["st_l"] == RADAR_FAIL and r["dist_l"] == pytest.approx(10.0)
        assert r["st_r"] == RADAR_FAIL and r["dist_r"] == pytest.approx(10.0)
    assert rows[2]["st_l"] == RADAR_OK and rows[2]["dist_l"] == pytest.approx(1.0)
    assert rows[2]["st_r"] == RADAR_OK and rows[2]["dist_r"] == pytest.approx(1.5)


def test_rin_tc02_lower_out_of_bounds():
    rows = run_steps((100, 0, 100, 0), (100, 0, 100, 0), (100, 0, 100, 0), (49, 0, 100, 0))
    assert rows[3]["st_l"] == RADAR_FAIL and rows[3]["dist_l"] == pytest.approx(10.0)
    assert rows[3]["st_r"] == RADAR_OK and rows[3]["dist_r"] == pytest.approx(1.0)


def test_rin_tc03_upper_out_of_bounds():
    rows = run_steps((100, 0, 100, 0), (100, 0, 100, 0), (100, 0, 100, 0), (501, 0, 100, 0))
    assert rows[3]["st_l"] == RADAR_FAIL and rows[3]["dist_l"] == pytest.approx(10.0)
    assert rows[3]["st_r"] == RADAR_OK and rows[3]["dist_r"] == pytest.approx(1.0)


def test_rin_tc04_invalid_sensor_status():
    rows = run_steps((100, 0, 100, 0), (100, 0, 100, 0), (100, 0, 100, 0), (100, 1, 100, 0))
    assert rows[3]["st_l"] == RADAR_FAIL and rows[3]["dist_l"] == pytest.approx(10.0)
    assert rows[3]["st_r"] == RADAR_OK and rows[3]["dist_r"] == pytest.approx(1.0)


def test_rin_tc05_fault_recovery_3_valid_samples():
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
    rows = run_steps(
        (200, 0, 200, 0),
        (200, 0, 200, 0),
        (501, 0, 501, 0),  # invalid -> reset
        (200, 0, 200, 0),
        (200, 0, 200, 0),
        (200, 0, 200, 0),  # 3rd valid after reset -> OK
    )
    assert rows[4]["st_l"] == RADAR_FAIL
    assert rows[5]["st_l"] == RADAR_OK and rows[5]["dist_l"] == pytest.approx(2.0)


def test_rin_tc07_boundary_min_and_max():
    rows = run_steps((50, 0, 100, 0), (50, 0, 100, 0), (50, 0, 100, 0), (500, 0, 100, 0))
    assert rows[2]["st_l"] == RADAR_OK and rows[2]["dist_l"] == pytest.approx(0.5)
    assert rows[3]["st_l"] == RADAR_OK and rows[3]["dist_l"] == pytest.approx(5.0)