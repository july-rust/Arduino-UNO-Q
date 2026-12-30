from datetime import timedelta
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
print("Weather PASS")
