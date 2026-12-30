"""Forward the NTP-synchronized Linux clock to the UNO Q MCU."""
import socket
import time
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo

import msgpack

SEOUL = ZoneInfo("Asia/Seoul")
SYNC = Path("/run/systemd/timesync/synchronized")


def encode(now):
    local = now.astimezone(SEOUL)
    date = (local.year - 2000) * 10000 + local.month * 100 + local.day
    return date * 1440 + local.hour * 60 + local.minute


def publish(value):
    with socket.socket(socket.AF_UNIX) as sock:
        sock.settimeout(2)
        sock.connect("/run/arduino-router.sock")
        sock.sendall(msgpack.packb([0, 1, "seoul_time", [value]]))
        decoder = msgpack.Unpacker(max_buffer_size=4096)
        while True:
            data = sock.recv(1024)
            if not data:
                raise ConnectionError("router closed")
            decoder.feed(data)
            for reply in decoder:
                if reply != [1, 1, None, True]:
                    raise ConnectionError(str(reply))
                return


def main():
    previous = None
    while True:
        now = datetime.now(SEOUL)
        if not (2020 <= now.year < 2100 and SYNC.exists()
                and 0 <= now.timestamp() - SYNC.stat().st_mtime < 7200):
            status = "Waiting for NTP"
        else:
            try:
                publish(encode(now))
                status = now.isoformat(timespec="minutes") + " ACK"
            except (OSError, ValueError) as error:
                status = f"Retry: {error}"
        if status != previous:
            print(status, flush=True)
            previous = status
        time.sleep(2)


if __name__ == "__main__":
    main()
