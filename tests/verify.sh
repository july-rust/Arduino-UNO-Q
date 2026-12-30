#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export PYTHONPATH=apps/SeoulScroll PYTHONDONTWRITEBYTECODE=1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for test in time_sync test_weather test_wifi_led; do
  python3 "tests/$test.py"
done
for test in clock weather scroll integration; do
  g++ -std=c++11 -Wall -Wextra -Werror "tests/$test.cpp" -o "$tmp/$test"
  "$tmp/$test"
done
echo "All seven suites passed"
