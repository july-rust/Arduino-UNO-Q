#!/bin/sh
set -eu
cd "$(dirname "$0")"
# Wait for the router and Docker when launched at boot.
until [ -S /run/arduino-router.sock ] && [ -d /run/systemd/timesync ] && docker info >/dev/null 2>&1; do
  sleep 1
done
exec docker run -d --rm --name seoul-time --network none --read-only \
  --cap-drop ALL --user "$(id -u):$(stat -c %g /run/arduino-router.sock)" \
  --mount type=bind,src=/run/arduino-router.sock,dst=/run/arduino-router.sock,readonly \
  --mount type=bind,src=/run/systemd/timesync,dst=/run/systemd/timesync,readonly \
  --mount "type=bind,src=$PWD/clock.py,dst=/clock.py,readonly" \
  --entrypoint python3 ghcr.io/arduino/app-bricks/python-apps-base:0.14.1 /clock.py
