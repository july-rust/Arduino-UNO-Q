"""Read KMA hourly observations for Seoul, station 108."""
import re
import time
from datetime import datetime, timedelta
from html import unescape
from urllib.request import urlopen

from clock import SEOUL, publish

URL = "https://www.weather.go.kr/w/obs-climate/land/city-obs.do"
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


def main():
    retry = 60
    while True:
        try:
            with urlopen(URL, timeout=12) as response:
                observed, icon, temp = parse(response.read(2000000).decode("utf-8"))
            now = datetime.now(SEOUL)
            ttl = remaining(observed, now)
            publish("seoul_weather", [icon, temp, ttl])
            due = observed + timedelta(hours=1, minutes=3)
            delay = max(300, int((due - now).total_seconds()))
            print(f"KMA 108 {observed.isoformat()} {'@~/*!='[icon]} {temp/10:.1f} C "
                  f"ack ttl={ttl}s next={delay}s", flush=True)
            retry = 60
        except Exception as exc:
            delay = retry
            retry = min(600, retry * 2)
            print(f"Weather retry in {delay}s: {exc}", flush=True)
        time.sleep(delay)


if __name__ == "__main__":
    main()
