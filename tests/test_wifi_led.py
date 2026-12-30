from pathlib import Path
from tempfile import TemporaryDirectory

from wifi_led import color, display, sample

with TemporaryDirectory() as tmp:
    dev = Path(tmp)
    assert sample(dev) is None
    (dev / "statistics").mkdir()
    for channel in ("red", "blue", "green"):
        (dev / f"unoq:user-{channel}1").mkdir()
    previous = last = None
    for up, rx, tx, expected in [
        (0, 0, 0, "red"), (1, 0, 0, "green"), (1, 0, 0, "green"),
        (1, 1, 0, "off"), (1, 1, 0, "green"), (1, 1, 1, "off"),
        (1, 1, 2, "green"), (1, 1, 3, "off"), (0, 1, 3, "red"),
        (1, 5, 7, "green")
    ]:
        (dev / "carrier").write_text(str(up))
        (dev / "operstate").write_text("up" if up else "down")
        (dev / "statistics/rx_packets").write_text(str(rx))
        (dev / "statistics/tx_packets").write_text(str(tx))
        current = sample(dev)
        last = color(previous, current, last)
        assert last == expected
        display(last, dev)
        for channel in ("red", "blue", "green"):
            value = (dev / f"unoq:user-{channel}1/brightness").read_text()
            assert int(value) == (channel == expected)
        previous = current
    (dev / "operstate").write_text("dormant")
    assert sample(dev) is None
print("Wi-Fi LED PASS")
