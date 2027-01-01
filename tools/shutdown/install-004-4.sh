#!/bin/sh
# Upgrade the 002-3 helper only. The controller, unit and protocol stay compatible.
set -eu
cd "$(dirname "$0")"
test "$(id -u)" = 0
exec 9>>/run/uno-off.lock
flock -n 9
for f in /run/uno-off.pending /run/uno-storage.failed /run/systemd/system/arduino-router.service.d/99-uno-off.conf; do
    test ! -e "$f"
done
test "$(systemctl is-system-running)" = running || test "$(systemctl is-system-running)" = degraded
h=/usr/local/libexec/uno-hold
b=/usr/local/libexec/uno-backup-004-4
sha256sum -c - <<HASH
90ad64928d3c714ebef9caf6bffc093f02e1c7903aea4d2256895912411321dd  /usr/local/bin/off
1dc15b2051437c6e291c2f292d014490da51419a8bf3531cf19f5d02059a5d04  $h
bb47924d7bcac6c8073bd16500b540bcecaef4c368dbe911fa32df1dd03b5af3  /etc/systemd/system/uno-hold.service
7af22192cf7a9a07d11d9151e7ecd2138584ec791cb5f6cfb3ac0dc2468d995f  uno-hold
HASH
"$h" version
install -d -m 700 "$b"
if test -e "$b/uno-hold"; then
    cmp "$h" "$b/uno-hold"
else
    cp -p "$h" "$b/uno-hold"
fi
t=$(mktemp "$h.XXXXXXXX")
trap 'rm -f "$t"' EXIT
install -m 755 uno-hold "$t"
echo "7af22192cf7a9a07d11d9151e7ecd2138584ec791cb5f6cfb3ac0dc2468d995f  $t" | sha256sum -c -
"$t" version
sync -f "$t"
mv -T "$t" "$h"
if ! (cmp uno-hold "$h" && sync -f "$h" && "$h" version); then
    install -m 755 "$b/uno-hold" "$t"
    mv -T "$t" "$h"
    sync -f "$h"
    echo "Restored 002-3" >&2
    exit 1
fi
echo "Installed 004-4"
