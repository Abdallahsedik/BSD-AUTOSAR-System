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
    """Execute sil_runner_dia.exe for one or more 6-tuple status steps and return parsed CSV rows."""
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


# ==============================================================================
# 1. Equivalence Partitioning (Happy Path)
# ==============================================================================

def test_dia_tc01_all_signals_ok():
    """DIA-TC-01 | Technique: Equivalence Partitioning | Trace: DIA-FR-05, DIA-FR-07.

    Verify healthy baseline: when all 6 monitored input statuses are OK,
    all 6 diagnostic events report DIAG_EVT_PASSED.
    """
    r = run_steps((OK, OK, OK, OK, OK, OK))[0]
    for k in KEYS:
        assert r[k] == EVT_PASSED


# ==============================================================================
# 2. Fault Injection & Channel Independence
# ==============================================================================

def test_dia_tc02_radar_left_fail_independent():
    """DIA-TC-02 | Technique: Fault Injection | Trace: DIA-FR-03, DIA-FR-06.

    Verify Radar Left independence: injecting RADAR_FAIL on Radar_Left alone
    sets rl_evt to DIAG_EVT_FAILED while the other 5 events remain DIAG_EVT_PASSED.
    """
    r = run_steps((FAIL, OK, OK, OK, OK, OK))[0]
    assert r["rl_evt"] == EVT_FAILED
    for k in KEYS[1:]:
        assert r[k] == EVT_PASSED


@pytest.mark.parametrize("fail_idx", [1, 2, 3, 4, 5])
def test_dia_tc03_each_remaining_signal_fails_independently(fail_idx):
    """DIA-TC-03 | Technique: Fault Injection | Trace: DIA-FR-03, DIA-FR-06.

    Verify independence of the remaining 5 channels (Radar_Right, Speed,
    TurnSignal, Gear, Steering): failing one signal sets only its corresponding
    event to DIAG_EVT_FAILED without affecting any other channel.
    """
    stim = [OK] * 6
    stim[fail_idx] = FAIL
    r = run_steps(tuple(stim))[0]
    for idx, k in enumerate(KEYS):
        assert r[k] == (EVT_FAILED if idx == fail_idx else EVT_PASSED)


# ==============================================================================
# 3. State Transition Testing (Recovery & Partial Recovery)
# ==============================================================================

def test_dia_tc04_recovery_resets_counter_to_passed():
    """DIA-TC-04 | Technique: State Transition | Trace: DIA-FR-05, DIA-FR-07.

    Verify full recovery: when all 6 signals transition from FAIL to OK,
    all debounce counters reset to 0 and all events return to DIAG_EVT_PASSED.
    """
    rows = run_steps(
        (FAIL, FAIL, FAIL, FAIL, FAIL, FAIL),
        (OK, OK, OK, OK, OK, OK),
    )
    for k in KEYS:
        assert rows[0][k] == EVT_FAILED
        assert rows[1][k] == EVT_PASSED


def test_dia_tc06_partial_recovery_independent_reset():
    """DIA-TC-06 | Technique: State Transition | Trace: DIA-FR-03, DIA-FR-05, DIA-FR-06.

    Verify partial recovery independence: when Radar_Left and Speed fail together,
    recovering only Speed resets spd_evt to DIAG_EVT_PASSED while rl_evt remains
    DIAG_EVT_FAILED and all unaffected channels stay DIAG_EVT_PASSED.
    """
    rows = run_steps(
        (FAIL, OK, FAIL, OK, OK, OK),
        (FAIL, OK, OK, OK, OK, OK),
    )
    # Step 1: both Radar_Left and Speed failed
    assert rows[0]["rl_evt"] == EVT_FAILED
    assert rows[0]["spd_evt"] == EVT_FAILED
    for k in ("rr_evt", "trn_evt", "gr_evt", "str_evt"):
        assert rows[0][k] == EVT_PASSED

    # Step 2: only Speed recovered; Radar_Left stays failed
    assert rows[1]["rl_evt"] == EVT_FAILED
    assert rows[1]["spd_evt"] == EVT_PASSED
    for k in ("rr_evt", "trn_evt", "gr_evt", "str_evt"):
        assert rows[1][k] == EVT_PASSED


# ==============================================================================
# 4. Boundary Value Analysis (Data Type Saturation / Anti-Overflow)
# ==============================================================================

def test_dia_tc05_counter_saturates_without_overflow():
    """DIA-TC-05 | Technique: BVA (uint8 Limit) | Trace: DIA-FR-04.

    Verify debounce counter saturation across 300 consecutive failing cycles:
    no uint8 wraparound occurs at step 256 (rows[255]) and all 6 events stay
    DIAG_EVT_FAILED through cycle 300.
    """
    steps = [(FAIL, FAIL, FAIL, FAIL, FAIL, FAIL)] * 300
    rows = run_steps(*steps)
    for r in (rows[0], rows[254], rows[255], rows[299]):
        for k in KEYS:
            assert r[k] == EVT_FAILED