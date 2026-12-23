#!/bin/sh
# Runs .githooks/pre-push against a throwaway repo. Usage: sh tools/test-pre-push.sh
hook=$(cd "$(dirname "$0")/.." && pwd)/.githooks/pre-push
tmp=$(mktemp -d) && trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/r" && cd "$tmp/r" && git init -q -b main . && git config user.email t@t && git config user.name t && git config core.autocrlf false
mkdir docs Module
printf '## Result log\n\n| Date | Commit |\n|------|--------|\n| 0 | `1111111` |\n' > docs/SMOKE_TEST.md
git add . && git commit -qm base
fail=0
push() { # expected-exit ref sha description; stderr kept in $tmp/err
  printf '%s %s %s %s\n' "$2" "$3" "$2" 0000000000000000000000000000000000000000 | sh "$hook" 2>"$tmp/err"
  got=$?; [ "$got" -eq "$1" ] || { echo "FAIL: $4 (exit $got, want $1)"; fail=1; }
}
mark() { git config vsaft.reviewed "$1"; }

git switch -qc unreviewed && echo a > Module/a.cpp && echo '| 1 | `abc1234` |' >> docs/SMOKE_TEST.md
git add . && git commit -qm a
mark 0; push 1 refs/heads/unreviewed "$(git rev-parse HEAD)" 'unreviewed branch is refused'
[ "$(grep -c '^Push refused' "$tmp/err")" -eq 1 ] || { echo 'FAIL: only the first refusal line carries the prefix'; fail=1; }
mark "$(git rev-parse HEAD)"; push 0 refs/heads/unreviewed "$(git rev-parse HEAD)" 'reviewed branch with an added row passes'

git switch -q main && git switch -qc touched && mkdir -p Module && echo b > Module/b.cpp && echo >> docs/SMOKE_TEST.md
git add . && git commit -qm b
mark "$(git rev-parse HEAD)"; push 1 refs/heads/touched "$(git rev-parse HEAD)" 'smoke file touched without a new row is refused'

git switch -q main && git switch -qc edited && mkdir -p Module && echo e > Module/e.cpp && sed -i 's/| 0 |/| 0 edited |/' docs/SMOKE_TEST.md
git add . && git commit -qm e
mark "$(git rev-parse HEAD)"; push 1 refs/heads/edited "$(git rev-parse HEAD)" 'editing an existing row is refused'

git switch -q main && git switch -qc swapped && mkdir -p Module && echo s > Module/s.cpp && sed -i 's/| 0 | `1111111` |/| 2 | `2222222` |/' docs/SMOKE_TEST.md
git add . && git commit -qm s
mark "$(git rev-parse HEAD)"; push 0 refs/heads/swapped "$(git rev-parse HEAD)" 'replacing a result-log row with a new one passes'

git switch -q main && git switch -qc notes && mkdir -p Module && echo n > Module/n.cpp && printf '\n## Notes\n\n| n | `abcdef1234` |\n' >> docs/SMOKE_TEST.md
git add . && git commit -qm n
mark "$(git rev-parse HEAD)"; push 1 refs/heads/notes "$(git rev-parse HEAD)" 'a hashed row outside the result log is refused'

git switch -q main && git rm -q docs/SMOKE_TEST.md && git commit -qm nosmoke && git switch -qc nofile && mkdir -p Module docs && echo f > Module/f.cpp && printf '## Result log\n\n| 3 | `3333333` |\n' > docs/SMOKE_TEST.md
git add . && git commit -qm f
mark "$(git rev-parse HEAD)"; push 0 refs/heads/nofile "$(git rev-parse HEAD)" 'a row added where the base has no smoke file passes'
# Drops the nosmoke commit from main, so later cases see the base with its smoke file.
git switch -q main && git reset -q --hard HEAD~1

git switch -q main && printf '| 8 | `6666666` | `5555555` |\n' >> docs/SMOKE_TEST.md && git commit -qam base2
git switch -qc secondcol && mkdir -p Module && echo k > Module/k.cpp && echo '| 9 | `5555555` |' >> docs/SMOKE_TEST.md
git add . && git commit -qm k
mark "$(git rev-parse HEAD)"; push 0 refs/heads/secondcol "$(git rev-parse HEAD)" 'a new first hash that is a later column in a base row passes'
git switch -q main

git tag v1 main
mark 0; push 0 refs/tags/v1 "$(git rev-parse v1)" 'tag push is not checked'

git switch -q --orphan orphan && mkdir -p Module && echo c > Module/c.cpp && git add Module/c.cpp && git commit -qm c
mark "$(git rev-parse HEAD)"; push 1 refs/heads/orphan "$(git rev-parse HEAD)" 'branch with no merge base is refused'

[ "$fail" -eq 0 ] && echo 'pre-push tests: ok'
exit "$fail"
