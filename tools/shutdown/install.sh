#!/bin/sh
set -eu
cd "$(dirname "$0")"
h=/usr/local/libexec/uno-hold
test "$(id -u)" = 0
test ! -e "$h.002"
echo "9e3ed80937441217628cd59b4e78795af498efca48ddbdedbc42a61bf1214b5f  $h" | sha256sum -c -
tmp=$(mktemp "$h.XXXXXX")
trap 'rm -f "$tmp"' EXIT
install -m 755 uno-hold "$tmp"
"$tmp" version
"$tmp" check
cp -p "$h" "$h.002"
mv -T "$tmp" "$h"
sync -f "$h"
cmp uno-hold "$h"
