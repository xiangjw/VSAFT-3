#!/bin/sh
# Usage: sh tools/add-smoke-row.sh '| date | `hash` | Pass | notes |'
# Inserts the row directly under the Result log table header, so the newest row is first.
f=$(cd "$(dirname "$0")/.." && pwd)/docs/SMOKE_TEST.md
[ -n "$1" ] || { echo "usage: $0 '<table row>'" >&2; exit 2; }
ROW=$1 awk '{ print } /^## Result log$/ { on = 1 } on && /^\|-+\|/ { print ENVIRON["ROW"]; on = 0 }' "$f" > "$f.tmp" && mv "$f.tmp" "$f"
