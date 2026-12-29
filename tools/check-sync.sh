#!/bin/sh
set -eu

fail() {
    printf 'FAIL - %s\n' "$1" >&2
    exit 1
}

cd "$(dirname "$0")/.."
[ "$(git remote get-url origin)" = 'https://github.com/july-rust/Arduino-UNO-Q.git' ] ||
    fail 'Check the origin URL.'
[ "$(git branch --show-current)" = main ] || fail 'Switch to main after saving your work.'
head=$(git rev-parse --verify HEAD)
remote=$(git rev-parse --verify refs/remotes/origin/main) || fail 'Fetch origin/main first.'
[ "$head" = "$remote" ] || fail 'HEAD differs from origin/main. Review git status.'
changes=$(git status --porcelain --untracked-files=normal)
[ -z "$changes" ] || fail 'Local changes detected. Review git status.'
printf 'PASS - main matches origin/main at %.12s, working tree clean.\n' "$head"
