from datetime import datetime, timedelta
from weather import parse, classify, remaining

page = ('<tr><td><a href="city-obs.do?tm=2026.12.30.21:00&amp;stn=108">서 울</a></td>'
        '<td>맑 음</td><td>16.5</td><td>0</td><td>0</td><td>-0.9</td><td>-5.5</td></tr>')
stamp, icon, temp = parse(page)
assert (icon, temp) == (0, -9)
assert remaining(stamp, stamp + timedelta(seconds=77)) == 5323
for i, name in enumerate(("맑음", "구름많음", "약한비", "진눈깨비", "뇌우", "박무")):
    assert classify(name, "") == i
assert classify("", "8") == 1
for bad in (page.replace("108", "109"), page.replace("-0.9", "&nbsp;"),
            page.replace("-0.9", "99.9"), page.replace("맑 음", "unknown")):
    try:
        parse(bad)
    except ValueError:
        continue
    raise AssertionError(bad)
for age in (-1, 5400):
    try:
        remaining(stamp, stamp + timedelta(seconds=age))
    except ValueError:
        continue
    raise AssertionError(age)

from unittest.mock import patch
from io import BytesIO
import weather


class Fragments(BytesIO):
    def read1(self, size):
        return super().read1(7)


stream = Fragments(("prefix" + page + "unused" * 1000).encode())
with patch.object(weather, "urlopen", return_value=stream):
    assert parse(weather.fetch()) == (stamp, 0, -9)
with patch.object(weather, "connected", side_effect=[True, False, True]), \
        patch.object(weather.time, "sleep") as sleep:
    weather.wait_online(60)
    assert sleep.call_count == 2
with patch.object(weather, "publish") as publish, patch.object(weather, "datetime") as dt:
    dt.strptime.side_effect = datetime.strptime
    dt.now.return_value = stamp + timedelta(seconds=5400)
    try:
        weather.deliver(page, "Cache")
    except ValueError:
        pass
    else:
        raise AssertionError("expired cache sent")
    publish.assert_not_called()
    dt.now.return_value = stamp + timedelta(seconds=77)
    weather.deliver(page, "Cache")
    publish.assert_called_once_with("seoul_weather", [0, -9, 5323])
print("Weather PASS")
