"""Forward the NTP-synchronized Linux clock to the UNO Q MCU."""
import socket
import time
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo

import msgpack

SEOUL = ZoneInfo("Asia/Seoul")
SYNC = Path("/run/systemd/timesync/synchronized")


CALIBRATE = 120
MIN_INTERVAL = 300
MAX_INTERVAL = 3600
TARGET_MS = 500


def encode(now):
    local = now.astimezone(SEOUL)
    date = local.year * 10000 + local.month * 100 + local.day
    seconds = local.hour * 3600 + local.minute * 60 + local.second
    return [date, seconds * 1000 + local.microsecond // 1000]


def interval(previous, current):
    # Estimate relative drift using round-trip midpoints. Include timing uncertainty.
    before, tick, latency = previous
    after, new_tick, new_latency = current
    span = after - before
    elapsed = (new_tick - tick) % (1 << 31)
    error = elapsed - span
    if span < 60000 or abs(error) > 10000:
        return CALIBRATE, error
    bound = abs(error) + (latency + new_latency) / 2 + 2
    seconds = int(TARGET_MS * span / (1000 * bound))
    return min(MAX_INTERVAL, max(MIN_INTERVAL, seconds)), error


def publish(method="seoul_sync", args=None):
    with socket.socket(socket.AF_UNIX) as sock:
        sock.settimeout(2)
        sock.connect("/run/arduino-router.sock")
        now = datetime.now(SEOUL)
        start = now.timestamp() * 1000
        sock.sendall(msgpack.packb([0, 1, method, encode(now) if args is None else args]))
        decoder = msgpack.Unpacker(max_buffer_size=4096)
        while True:
            data = sock.recv(1024)
            if not data:
                raise ConnectionError("router closed")
            decoder.feed(data)
            for reply in decoder:
                end = time.time() * 1000
                if (len(reply) != 4 or reply[:3] != [1, 1, None]
                        or type(reply[3]) is not int or reply[3] < 0 or end < start):
                    raise ConnectionError(str(reply))
                return ((start + end) / 2, reply[3], end - start)


def synchronized():
    try:
        return 0 <= time.time() - SYNC.stat().st_mtime < 7200
    except OSError:
        return False


def main():
    previous = None
    retry = 5
    while True:
        try:
            now = datetime.now(SEOUL)
            if not (2020 <= now.year <= 2099 and synchronized()):
                time.sleep(1 if previous is None else 5)
                continue
            sample = publish()
            delay, error = interval(previous, sample) if previous else (CALIBRATE, None)
            drift = "initial" if error is None else f"error={error:+.2f}ms"
            print(now.isoformat(timespec="seconds"), drift,
                  f"rtt={sample[2]:.2f}ms next={delay}s", flush=True)
            previous = sample
            retry = 5
        except (OSError, ValueError, TypeError) as exc:
            print(f"Retry in {retry}s: {exc}", flush=True)
            delay = retry
            retry = min(retry * 2, 300)
            previous = None
        time.sleep(delay)


if __name__ == "__main__":
    main()
