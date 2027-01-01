import json
from datetime import datetime, timedelta
from weather import parse, classify, remaining

item = dict(naverRgnCd="09650106", lareaNm="서울특별시", mareaNm="서초구", sareaNm="잠원동",
            aplYmd="20261230", aplTm="21", tmpr=-0.9, wetrTxt="맑음")
page = json.dumps(item)
stamp, icon, temp = parse(page)
assert (icon, temp) == (0, -9)
assert remaining(stamp, stamp + timedelta(seconds=77)) == 5323
for i, name in enumerate(("맑음", "구름많음", "약한비", "진눈깨비", "뇌우", "박무")):
    assert classify(name, "") == i
assert classify("", "8") == 1
for change in (dict(naverRgnCd="09650107"), dict(tmpr=None), dict(tmpr=99.9),
               dict(wetrTxt="unknown"), dict(aplTm="25"), dict(sareaNm="다른동")):
    bad = json.dumps({**item, **change})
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


document = json.dumps({"hourly": [{"tmpr": 12}], "cpName": "KMA", "nowFcast": item})
with patch.object(weather, "urlopen", return_value=BytesIO(document.encode())):
    assert parse(weather.fetch()) == (stamp, 0, -9)
for wrong in (document.replace("KMA", "other"), document.replace("nowFcast", "forecast")):
    try:
        weather.extract(wrong)
    except ValueError:
        continue
    else:
        raise AssertionError("wrong provider or forecast")
with patch.object(weather, "publish") as signal, patch.object(weather, "connected", side_effect=[True, False, False, True]), \
        patch.object(weather.time, "sleep") as sleep:
    weather.wait_online(60)
    assert sleep.call_count == 3
    signal.assert_called_once_with("seoul_weather", [-1, 0, 0])
with patch.object(weather, "publish", side_effect=OSError("offline")):
    assert not weather.report_unavailable()
with patch.object(weather, "connected", return_value=True), patch.object(weather, "publish") as signal:
    weather.wait_online(0)
    signal.assert_not_called()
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
