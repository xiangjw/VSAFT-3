#!/bin/sh
# Runs .githooks/pre-push against a throwaway repo. Usage: sh tools/test-pre-push.sh
hook=$(cd "$(dirname "$0")/.." && pwd)/.githooks/pre-push
tmp=$(mktemp -d) && trap 'rm -rf "$tmp"' EXIT
cd "$tmp" && git init -q -b main . && git config user.email t@t && git config user.name t && git config core.autocrlf false
mkdir docs Module
printf '## Result log\n\n| Date | Commit |\n|------|--------|\n' > docs/SMOKE_TEST.md
git add . && git commit -qm base
fail=0
push() { # expect(0|1) ref sha
  printf '%s %s %s %s\n' "$2" "$3" "$2" 0000000000000000000000000000000000000000 | sh "$hook" 2>/dev/null
  got=$?; [ "$got" -eq "$1" ] || { echo "FAIL: $4 (exit $got, want $1)"; fail=1; }
}
mark() { git config vsaft.reviewed "$1"; }

git switch -qc unreviewed && echo a > Module/a.cpp && echo '| 1 | `abc1234` |' >> docs/SMOKE_TEST.md
git add . && git commit -qm a
mark 0; push 1 refs/heads/unreviewed "$(git rev-parse HEAD)" 'unreviewed branch is refused'
mark "$(git rev-parse HEAD)"; push 0 refs/heads/unreviewed "$(git rev-parse HEAD)" 'reviewed branch with an added row passes'

git switch -q main && git switch -qc touched && mkdir -p Module && echo b > Module/b.cpp && echo >> docs/SMOKE_TEST.md
git add . && git commit -qm b
mark "$(git rev-parse HEAD)"; push 1 refs/heads/touched "$(git rev-parse HEAD)" 'smoke file touched without a new row is refused'

git tag v1 main
mark 0; push 0 refs/tags/v1 "$(git rev-parse v1)" 'tag push is not checked'

git switch -q --orphan orphan && mkdir -p Module && echo c > Module/c.cpp && git add Module/c.cpp && git commit -qm c
mark "$(git rev-parse HEAD)"; push 1 refs/heads/orphan "$(git rev-parse HEAD)" 'branch with no merge base is refused'

[ "$fail" -eq 0 ] && echo 'pre-push tests: ok'
exit "$fail"
