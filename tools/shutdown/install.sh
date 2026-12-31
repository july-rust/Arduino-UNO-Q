#!/bin/sh
set -eu
cd "$(dirname "$0")"
test "$(id -u)" = 0
exec 9>>/run/uno-off.lock
flock -n 9
test ! -e /run/uno-off.pending
test ! -e /run/systemd/system/arduino-router.service.d/99-uno-off.conf
h=/usr/local/libexec/uno-hold
o=/usr/local/bin/off
u=/etc/systemd/system/uno-hold.service
b=/usr/local/libexec/uno-backup-002-1
sha256sum -c - <<HASH
523a7c9be4d26d79c751d18e6d167c184793e05c025f3d2555ae1bcca0a4c7c9  $o
fe23e784b9db22b7a417f310d838e7c90a03644fc4e24dc9d3e1ace9a846ce5a  $h
e6cbb7b55354b9a63f687d88f40640492efeeded6b4780dd552b3b5be9ecb775  $u
HASH
"$h" verify
systemd-analyze verify ./uno-hold.service
mkdir -m 700 "$b"
cp -p "$h" "$o" "$u" "$b/"
replace() {
    t=$(mktemp "$2.XXXXXXXX")
    install -m "$3" "$1" "$t"
    mv -T "$t" "$2"
}
rollback() {
    trap - EXIT
    replace "$b/uno-hold" "$h" 755
    replace "$b/off" "$o" 755
    replace "$b/uno-hold.service" "$u" 644
    systemctl daemon-reload
    echo "Restored 002-1" >&2
    exit 1
}
trap rollback EXIT
replace uno-hold "$h" 755
replace uno-hold.service "$u" 644
replace off "$o" 755
systemctl daemon-reload
cmp "$h" uno-hold
cmp "$o" off
cmp "$u" uno-hold.service
sync -f "$h"
trap - EXIT
echo "Installed 002-2"
