import csv
import io
import subprocess
from pathlib import Path
import pytest

RUNNER = Path(__file__).parent / "sil_runner_dia.exe"

OK = 0      # RADAR_OK / SIGNAL_OK
FAIL = 1    # RADAR_FAIL / SIGNAL_FAIL
EVT_PASSED = 0
EVT_FAILED = 1

KEYS = ("rl_evt", "rr_evt", "spd_evt", "trn_evt", "gr_evt", "str_evt")


def run_steps(*steps):
    args = [",".join(str(v) for v in s) for s in steps]
    res = subprocess.run([str(RUNNER), *args], capture_output=True, text=True, check=True)
    reader = csv.DictReader(io.StringIO(res.stdout))
    return [
        {
            "step": int(r["step"]),
            **{k: int(r[k]) for k in KEYS},
        }
        for r in reader
    ]


def test_dia_tc01_all_signals_ok():
    r = run_steps((OK, OK, OK, OK, OK, OK))[0]
    for k in KEYS:
        assert r[k] == EVT_PASSED


def test_dia_tc02_radar_left_fail_independent():
    r = run_steps((FAIL, OK, OK, OK, OK, OK))[0]
    assert r["rl_evt"] == EVT_FAILED
    for k in KEYS[1:]:
        assert r[k] == EVT_PASSED


@pytest.mark.parametrize("fail_idx", [1, 2, 3, 4, 5])
def test_dia_tc03_each_remaining_signal_fails_independently(fail_idx):
    stim = [OK] * 6
    stim[fail_idx] = FAIL
    r = run_steps(tuple(stim))[0]
    for idx, k in enumerate(KEYS):
        assert r[k] == (EVT_FAILED if idx == fail_idx else EVT_PASSED)


def test_dia_tc04_recovery_resets_counter_to_passed():
    rows = run_steps(
        (FAIL, FAIL, FAIL, FAIL, FAIL, FAIL),
        (OK, OK, OK, OK, OK, OK),
    )
    for k in KEYS:
        assert rows[0][k] == EVT_FAILED
        assert rows[1][k] == EVT_PASSED


def test_dia_tc05_counter_saturates_without_overflow():
    # 300 consecutive failing cycles must keep all events FAILED (no uint8 wraparound)
    steps = [(FAIL, FAIL, FAIL, FAIL, FAIL, FAIL)] * 300
    rows = run_steps(*steps)
    for r in (rows[0], rows[254], rows[255], rows[299]):
        for k in KEYS:
            assert r[k] == EVT_FAILED
