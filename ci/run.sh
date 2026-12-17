#!/usr/bin/env bash
# esp-iot-projects local CI. Usage: ci/run.sh [--fast]
#   fast : shell syntax, Python syntax, every project has platformio.ini + src/, BUILD_STATUS.md
#          lists every project and no failures (no PlatformIO, no network)
#   full : fast, then compile every project with ci/build_all.sh (needs `pio` or PIO=...)
# bash 3.2-safe.
set -u
cd "$(dirname "$0")/.." || exit 1
FAST=0
for a in "$@"; do
  case "$a" in
    --fast) FAST=1 ;;
    -h | --help) sed -n 2,6p "$0"; exit 0 ;;
    *) echo "unknown option: $a" >&2; exit 64 ;;
  esac
done
PY="${PYTHON:-python3}"
FAILED=0
step() { echo "== $1"; }
bad() { echo "FAIL: $1"; FAILED=1; }

step "shell syntax"
for s in ci/*.sh tools/*.sh; do
  [ -f "$s" ] || continue
  bash -n "$s" || bad "bash -n $s"
done

step "python syntax"
for f in tools/*.py python-simulation/*.py; do
  [ -f "$f" ] || continue
  "$PY" -c 'import ast,sys; ast.parse(open(sys.argv[1]).read(), sys.argv[1])' "$f" || bad "syntax $f"
done

step "project layout"
projects="$(find [0-9][0-9]-* -name platformio.ini -not -path '*/.pio/*' | xargs -n1 dirname | sort)"
count=0
for p in $projects; do
  count=$((count + 1))
  ls "$p"/src/*.cpp >/dev/null 2>&1 || bad "$p has no src/*.cpp"
  grep -q '^\[env:' "$p/platformio.ini" || bad "$p/platformio.ini has no [env:...]"
done
echo "$count projects"

step "BUILD_STATUS.md"
if [ -f BUILD_STATUS.md ]; then
  for p in $projects; do
    grep -q "^| \[$p\](" BUILD_STATUS.md || bad "$p missing from BUILD_STATUS.md"
  done
  grep -q '| \*\*fail\*\* |' BUILD_STATUS.md && bad "BUILD_STATUS.md lists a failing project outside unverified/"
else
  bad "BUILD_STATUS.md missing (run ci/build_all.sh)"
fi

if [ "$FAST" = 0 ] && [ "$FAILED" = 0 ]; then
  step "compile all (ci/build_all.sh)"
  bash ci/build_all.sh || bad "compile"
fi

if [ "$FAILED" = 0 ]; then echo "ci: ok"; else echo "ci: FAILED"; fi
exit "$FAILED"
