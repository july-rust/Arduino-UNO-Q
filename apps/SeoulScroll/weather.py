"""Read the current KMA conditions shown by Naver for Jamwon-dong."""
import json
import math
import re
import time
from datetime import datetime, timedelta
from pathlib import Path
from urllib.request import urlopen

from clock import SEOUL, publish, synchronized

URL = "https://weather.naver.com/today/09650106"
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


def parse(row):
    item = json.loads(row)
    if (item["naverRgnCd"], item["lareaNm"], item["mareaNm"], item["sareaNm"]) != (
            "09650106", "서울특별시", "서초구", "잠원동"):
        raise ValueError("unexpected Naver region")
    stamp = item["aplYmd"] + item["aplTm"]
    if not re.fullmatch(r"[0-9]{10}", stamp):
        raise ValueError("invalid observation time")
    observed = datetime.strptime(stamp, "%Y%m%d%H").replace(tzinfo=SEOUL)
    temp = item["tmpr"]
    if type(temp) not in (int, float) or not math.isfinite(temp) or abs(temp) > 50:
        raise ValueError("invalid temperature")
    return observed, classify(item["wetrTxt"], ""), round(temp * 10)


def remaining(observed, now):
    age = (now - observed).total_seconds()
    if age < 0 or age > MAX_AGE - 1:
        raise ValueError("invalid observation age")
    return int(MAX_AGE - age)


CACHE = Path("/cache/jamwon.json")
WLAN = Path("/wlan")


def extract(page):
    for match in re.finditer(r'"cpName"\s*:\s*"KMA"\s*,\s*"nowFcast"\s*:\s*', page):
        item, _ = json.JSONDecoder().raw_decode(page, match.end())
        if isinstance(item, dict) and item.get("naverRgnCd") == "09650106":
            return json.dumps(item, ensure_ascii=False)
    raise ValueError("Naver KMA current conditions missing")


def fetch():
    with urlopen(URL, timeout=8) as response:
        return extract(response.read(2000000).decode("utf-8"))


def deliver(row, source):
    observed, icon, temp = parse(row)
    now = datetime.now(SEOUL)
    ttl = remaining(observed, now)
    publish("seoul_weather", [icon, temp, ttl])
    print(f"{source} Jamwon 09650106 {observed.isoformat()} {'@~/*!='[icon]} {temp/10:.1f} C "
          f"ack ttl={ttl}s", flush=True)
    return max(300, int((observed + timedelta(hours=1, minutes=3) - now).total_seconds()))


def connected():
    try:
        return (WLAN / "operstate").read_text().strip() == "up"
    except OSError:
        return False


def report_unavailable():
    # A status message, never an observation. Keep the on-disk cache intact.
    try:
        publish("seoul_weather", [-1, 0, 0])
        return True
    except Exception as exc:
        print(f"SYNC notification failed: {exc}", flush=True)
        return False


def wait_online(seconds):
    deadline = time.monotonic() + seconds
    lost = notified = False
    retry_at = 0
    while True:
        if not connected():
            lost = True
            if not notified and time.monotonic() >= retry_at:
                notified = report_unavailable()
                retry_at = time.monotonic() + 5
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
            delay = deliver(row, "Naver/KMA")
            print(f"Fetch {time.monotonic()-started:.2f}s next={delay}s", flush=True)
            retry = 5
        except Exception as exc:
            print(f"Weather retry in {retry}s: {exc}", flush=True)
            report_unavailable()
            wait_online(retry)
            retry = min(60, retry * 2)
            continue
        try:
            tmp = CACHE.with_suffix(".tmp")
            tmp.write_text(row)
            tmp.replace(CACHE)
        except OSError as exc:
            print(f"Cache write failed: {exc}", flush=True)
        wait_online(delay)


if __name__ == "__main__":
    main()
