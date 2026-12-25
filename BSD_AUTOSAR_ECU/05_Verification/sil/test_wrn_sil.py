import csv
import io
import subprocess
from pathlib import Path

RUNNER = Path(__file__).parent / "sil_runner_wrn.exe"

BSD_CLEAR, BSD_WARNING, BSD_ALERT = 0, 1, 2
LED_OFF, LED_ON = 0, 1


def run_steps(*steps):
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


def test_wrn_tc01_both_clear():
    r = run_steps((BSD_CLEAR, BSD_CLEAR))[0]
    assert r["led_l"] == LED_OFF and r["led_r"] == LED_OFF
    assert r["warn_l"] == BSD_CLEAR and r["warn_r"] == BSD_CLEAR


def test_wrn_tc02_left_warning_right_clear():
    r = run_steps((BSD_WARNING, BSD_CLEAR))[0]
    assert r["led_l"] == LED_ON and r["led_r"] == LED_OFF
    assert r["warn_l"] == BSD_WARNING and r["warn_r"] == BSD_CLEAR


def test_wrn_tc03_left_alert_right_clear():
    r = run_steps((BSD_ALERT, BSD_CLEAR))[0]
    assert r["led_l"] == LED_ON and r["led_r"] == LED_OFF
    assert r["warn_l"] == BSD_ALERT and r["warn_r"] == BSD_CLEAR


def test_wrn_tc04_left_clear_right_alert():
    r = run_steps((BSD_CLEAR, BSD_ALERT))[0]
    assert r["led_l"] == LED_OFF and r["led_r"] == LED_ON
    assert r["warn_l"] == BSD_CLEAR and r["warn_r"] == BSD_ALERT