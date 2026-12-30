"""Run with PYTHONPATH=apps/SeoulScroll python3 tests/time_sync.py."""
from datetime import datetime, timezone
from clock import encode, interval, CALIBRATE, MIN_INTERVAL, MAX_INTERVAL

assert encode(datetime(2026,12,31,15,tzinfo=timezone.utc)) == [20270101,0]
assert encode(datetime(2024,2,28,15,0,0,123000,tzinfo=timezone.utc)) == [20240229,123]
first = (0, 0, 2)
assert interval(first, (120000,120000,2)) == (MAX_INTERVAL,0)
assert interval(first, (120000,120036,2)) == (1500,36)
assert interval(first, (120000,119964,2)) == (1500,-36)
assert interval(first, (120000,120220,2)) == (MIN_INTERVAL,220)
assert interval(first, (120000,0,2))[0] == CALIBRATE
assert interval((0,2**31-5000,2), (120000,115000,2)) == (MAX_INTERVAL,0)
print("Time sync PASS")
