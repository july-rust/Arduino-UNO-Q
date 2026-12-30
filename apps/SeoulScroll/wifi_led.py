"""UNO Q user RGB LED1. Sample only the Wi-Fi interface, without network probes."""
import signal
import time
from pathlib import Path

WLAN = Path("/sys/class/net/wlan0")
LEDS = Path("/sys/class/leds")
PERIOD = 0.100


def sample(device):
    try:
        if (device / "carrier").read_text().strip() != "1":
            return None
        if (device / "operstate").read_text().strip() != "up":
            return None
        return tuple(int((device / "statistics" / name).read_text())
                     for name in ("rx_packets", "tx_packets"))
    except (OSError, ValueError):
        return None


def color(previous, current, last):
    if current is None:
        return "red"
    if previous is not None and current != previous and last == "green":
        return "off"
    return "green"


def display(state, leds=LEDS):
    # Turn inactive channels off first to avoid a yellow flash.
    for channel in ("blue", "red", "green"):
        if channel != state:
            (leds / f"unoq:user-{channel}1/brightness").write_text("0")
    if state != "off":
        (leds / f"unoq:user-{state}1/brightness").write_text("1")


def stop(*_):
    raise SystemExit


def main():
    signal.signal(signal.SIGTERM, stop)
    last = previous = None
    deadline = time.monotonic()
    try:
        while True:
            current = sample(WLAN)
            state = color(previous, current, last)
            if state != last:
                try:
                    display(state)
                    last = state
                except OSError:
                    # LED nodes may be unavailable early in boot.
                    last = None
            previous = current
            deadline += PERIOD
            now = time.monotonic()
            if deadline <= now:
                deadline = now + PERIOD
            time.sleep(deadline - now)
    finally:
        display("off")


if __name__ == "__main__":
    main()
