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
b=/usr/local/libexec/uno-backup-002-2
sha256sum -c - <<HASH
90ad64928d3c714ebef9caf6bffc093f02e1c7903aea4d2256895912411321dd  $o
fee593cc74448dc5655e0ea4fcdabe3be721aa72363db9f0ed8faf7cf5f75cb3  $h
bb47924d7bcac6c8073bd16500b540bcecaef4c368dbe911fa32df1dd03b5af3  $u
HASH
"$h" verify
python3 -IS ./uno-hold version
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
    echo "Restored 002-2" >&2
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
echo "Installed 002-3"
