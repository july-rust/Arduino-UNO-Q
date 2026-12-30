"""Read KMA hourly observations for Seoul, station 108."""
import re
import time
from datetime import datetime, timedelta
from html import unescape
from urllib.request import urlopen

from pathlib import Path

from clock import SEOUL, publish, synchronized

URL = "https://www.weather.go.kr/w/weather/land/city-obs.do"
MAX_AGE = 5400


def classify(sky, cloud):
    for index, terms in ((4, ("뇌", "천둥", "번개")), (3, ("눈", "진눈깨비", "싸락", "우박")),
                         (2, ("비", "소나기")), (5, ("안개", "박무", "연무")),
                         (1, ("흐림", "구름")), (0, ("맑음",))):
        if any(term in sky for term in terms):
            return index
    if not sky and cloud.isdigit() and 0 <= int(cloud) <= 10:
        return int(int(cloud) > 2)
    raise ValueError("unknown weather")


def parse(page):
    for row in re.findall(r"<tr\b[^>]*>(.*?)</tr>", page, re.S | re.I):
        cells = re.findall(r"<td\b[^>]*>(.*?)</td>", row, re.S | re.I)
        if not cells or not re.search(r'[?&]stn=108(?:[&"]|$)', unescape(cells[0])):
            continue
        values = ["".join(unescape(re.sub("<[^>]*>", "", c)).split()) for c in cells]
        if len(values) < 7 or values[0] != "서울":
            raise ValueError("unexpected station layout")
        stamp = re.search(r'[?&]tm=(\d{4}\.\d\d\.\d\d\.\d\d:\d\d)', unescape(cells[0]))
        if not stamp or not re.fullmatch(r"-?\d{1,2}\.\d", values[5]):
            raise ValueError("missing observation")
        observed = datetime.strptime(stamp[1], "%Y.%m.%d.%H:%M").replace(tzinfo=SEOUL)
        tenths = int(values[5].replace(".", ""))
        if abs(tenths) > 500:
            raise ValueError("temperature outside range")
        return observed, classify(values[1], values[3]), tenths
    raise ValueError("Seoul station missing")


def remaining(observed, now):
    age = (now - observed).total_seconds()
    if age < 0 or age > MAX_AGE - 1:
        raise ValueError("invalid observation age")
    return int(MAX_AGE - age)


CACHE = Path("/cache/seoul.html")
WLAN = Path("/wlan")


def fetch():
    # Stop after the complete Seoul row, avoiding the rest of the national table.
    with urlopen(URL, timeout=8) as response:
        data = bytearray()
        while len(data) < 2000000:
            block = response.read1(8192)
            if not block:
                break
            data.extend(block)
            pos = data.find(b'stn=108"')
            if pos < 0:
                pos = data.find(b"stn=108&")
            if pos >= 0:
                start = data.rfind(b"<tr", 0, pos)
                end = data.find(b"</tr>", pos)
                if start >= 0 and end >= 0:
                    return data[start:end+5].decode("utf-8")
        # Preserve the full parser for variations in tag capitalization.
        return data.decode("utf-8")


def deliver(row, source):
    observed, icon, temp = parse(row)
    now = datetime.now(SEOUL)
    ttl = remaining(observed, now)
    publish("seoul_weather", [icon, temp, ttl])
    print(f"{source} 108 {observed.isoformat()} {'@~/*!='[icon]} {temp/10:.1f} C "
          f"ack ttl={ttl}s", flush=True)
    return max(300, int((observed + timedelta(hours=1, minutes=3) - now).total_seconds()))


def connected():
    try:
        return (WLAN / "operstate").read_text().strip() == "up"
    except OSError:
        return False


def wait_online(seconds):
    deadline = time.monotonic() + seconds
    lost = False
    while True:
        if not connected():
            lost = True
        elif lost or time.monotonic() >= deadline:
            return
        time.sleep(1)


def main():
    while not synchronized():
        time.sleep(1)
    try:
        deliver(CACHE.read_text(), "Cache")
    except FileNotFoundError:
        pass
    except Exception as exc:
        print(f"Cache skipped: {exc}", flush=True)
    retry = 5
    while True:
        wait_online(0)
        try:
            started = time.monotonic()
            row = fetch()
            delay = deliver(row, "KMA")
            print(f"Fetch {time.monotonic()-started:.2f}s next={delay}s", flush=True)
            retry = 5
        except Exception as exc:
            print(f"Weather retry in {retry}s: {exc}", flush=True)
            wait_online(retry)
            retry = min(60, retry * 2)
            continue
        try:
            tmp = CACHE.with_suffix(".tmp")
            tmp.write_text(row)
            tmp.replace(CACHE)
        except OSError as exc:
            print(f"Cache write failed: {exc}", flush=True)
        time.sleep(delay)


if __name__ == "__main__":
    main()
