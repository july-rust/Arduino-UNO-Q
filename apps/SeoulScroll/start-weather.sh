#!/bin/sh
set -eu
cd "$(dirname "$0")"
# Ask for fresh scans only during startup and only while disconnected.
(
  for wait in 1 2 3 5 8 10 10 10 10; do
    sleep "$wait"
    [ "$(cat /sys/class/net/wlan0/operstate 2>/dev/null || true)" != up ] || exit 0
    state=$(LC_ALL=C nmcli -g GENERAL.STATE device show wlan0 2>/dev/null || true)
    case "$state" in
      30*) nmcli device wifi rescan ifname wlan0 >/dev/null 2>&1 || true ;;
    esac
  done
) </dev/null >/dev/null 2>&1 &
cache="$HOME/.cache/seoul-weather"
mkdir -p "$cache"
# Wait for the router and Docker when launched at boot.
until [ -r /sys/class/net/wlan0/operstate ] && [ -S /run/arduino-router.sock ] && [ -d /run/systemd/timesync ] && docker info >/dev/null 2>&1; do
  sleep 1
done
exec docker run -d --rm --name seoul-weather --network bridge --dns 1.1.1.1 --dns 1.0.0.1 --read-only \
  --cap-drop ALL --user "$(id -u):$(stat -c %g /run/arduino-router.sock)" \
  --mount type=bind,src=/sys/class/net/wlan0,dst=/wlan,readonly \
  --mount type=bind,src=/run/systemd/timesync,dst=/run/systemd/timesync,readonly \
  --mount "type=bind,src=$cache,dst=/cache" \
  --mount type=bind,src=/run/arduino-router.sock,dst=/run/arduino-router.sock,readonly \
  --mount "type=bind,src=$PWD/clock.py,dst=/clock.py,readonly" \
  --mount "type=bind,src=$PWD/weather.py,dst=/weather.py,readonly" \
  --entrypoint python3 ghcr.io/arduino/app-bricks/python-apps-base:0.14.1 /weather.py
