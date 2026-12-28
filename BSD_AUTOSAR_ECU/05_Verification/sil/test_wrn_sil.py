import csv
import io
import subprocess
from pathlib import Path
import pytest

RUNNER = Path(__file__).parent / "sil_runner_wrn.exe"

BSD_CLEAR, BSD_WARNING, BSD_ALERT = 0, 1, 2
LED_OFF, LED_ON = 0, 1


def run_steps(*steps):
    """Execute sil_runner_wrn.exe for one or more (left, right) BSD state steps and return parsed CSV rows."""
    args = [f"{s[0]},{s[1]}" for s in steps]
    res = subprocess.run([str(RUNNER), *args], capture_output=True, text=True, check=True)
    reader = csv.DictReader(io.StringIO(res.stdout))
    return [
        {
            "step": int(r["step"]),
            "led_l": int(r["led_l"]),
            "led_r": int(r["led_r"]),
            "warn_l": int(r["warn_l"]),
            "warn_r": int(r["warn_r"]),
        }
        for r in reader
    ]


# ==============================================================================
# 1. Decision Table Testing (Exhaustive 3x3 State Combinations)
# ==============================================================================

@pytest.mark.parametrize(
    "state_l, state_r, expected_led_l, expected_led_r",
    [
        pytest.param(BSD_CLEAR,   BSD_CLEAR,   LED_OFF, LED_OFF, id="WRN-TC-01_clear_clear"),
        pytest.param(BSD_WARNING, BSD_CLEAR,   LED_ON,  LED_OFF, id="WRN-TC-02_warn_clear"),
        pytest.param(BSD_ALERT,   BSD_CLEAR,   LED_ON,  LED_OFF, id="WRN-TC-03_alert_clear"),
        pytest.param(BSD_CLEAR,   BSD_ALERT,   LED_OFF, LED_ON,  id="WRN-TC-04_clear_alert"),
        pytest.param(BSD_CLEAR,   BSD_WARNING, LED_OFF, LED_ON,  id="WRN-TC-05_clear_warn"),
        pytest.param(BSD_WARNING, BSD_WARNING, LED_ON,  LED_ON,  id="WRN-TC-06_warn_warn"),
        pytest.param(BSD_WARNING, BSD_ALERT,   LED_ON,  LED_ON,  id="WRN-TC-07_warn_alert"),
        pytest.param(BSD_ALERT,   BSD_WARNING, LED_ON,  LED_ON,  id="WRN-TC-08_alert_warn"),
        pytest.param(BSD_ALERT,   BSD_ALERT,   LED_ON,  LED_ON,  id="WRN-TC-09_alert_alert"),
    ],
)
def test_wrn_decision_table_all_combinations(state_l, state_r, expected_led_l, expected_led_r):
    """WRN-TC-01..09 | Technique: Decision Table (Exhaustive 3x3) | Trace: WRN-FR-01..07.

    Verify every possible (BSD_State_Left, BSD_State_Right) combination:
    warning states pass through unchanged, and each LED turns LED_ON for
    BSD_WARNING or BSD_ALERT and LED_OFF for BSD_CLEAR independently.
    """
    r = run_steps((state_l, state_r))[0]
    assert r["led_l"] == expected_led_l
    assert r["led_r"] == expected_led_r
    assert r["warn_l"] == state_l
    assert r["warn_r"] == state_r