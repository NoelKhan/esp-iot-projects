#!/usr/bin/env bash
# Local CI for esp-iot-projects. Build only: nothing here touches a board.
#
#   bash ci/run.sh          # preflight, static, sims, compile every project in projects.txt
#   bash ci/run.sh --fast   # same, but compile only the subset in ci/fast-projects.txt
#
# Writes .data/ci/<run-id>/report.md (plus one build log per project) and exits
# non-zero if any stage fails.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
ROOT=$PWD

FAST=0
[[ "${1:-}" == "--fast" ]] && FAST=1

RUN_ID=$(date +%Y%m%d-%H%M%S)
OUT=$ROOT/.data/ci/$RUN_ID
mkdir -p "$OUT"
REPORT=$OUT/report.md
FAILED=0

say() { printf '%s\n' "$*" | tee -a "$REPORT"; }
stage() { say ""; say "## $1"; }
fail() { say "FAIL: $*"; FAILED=1; }

# Find tools. Inside the Self-made monorepo the PlatformIO core (toolchains, ~10 GB)
# lives in <monorepo>/.local-ci/tools/platformio so nothing lands in ~/.platformio.
if [[ -z "${PLATFORMIO_CORE_DIR:-}" ]]; then
  dir=$ROOT
  while [[ "$dir" != "/" ]]; do
    if [[ -d "$dir/.local-ci/tools" ]]; then
      export PLATFORMIO_CORE_DIR=$dir/.local-ci/tools/platformio
      break
    fi
    dir=$(dirname "$dir")
  done
fi
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=no
if [[ -x "$ROOT/.venv/bin/pio" ]]; then
  PY=$ROOT/.venv/bin/python
  export PIO=$ROOT/.venv/bin/pio
else
  PY=${PYTHON:-python3}
  export PIO=${PIO:-pio}
fi

say "# esp-iot-projects CI ($RUN_ID, $([[ $FAST == 1 ]] && echo fast || echo full))"

stage "preflight"
if ! "$PIO" --version >/dev/null 2>&1; then
  fail "PlatformIO not found. Run: make setup (or pip install platformio)"
else
  say "- $("$PIO" --version)"
  say "- core dir: ${PLATFORMIO_CORE_DIR:-~/.platformio}"
fi
say "- python: $("$PY" --version 2>&1)"

stage "static"
if "$PY" ci/check_layout.py >"$OUT/static.log" 2>&1; then
  say "- $(tail -1 "$OUT/static.log")"
else
  cat "$OUT/static.log" | tee -a "$REPORT"
  fail "layout or secret check"
fi
if command -v shellcheck >/dev/null; then
  if shellcheck ci/*.sh >"$OUT/shellcheck.log" 2>&1; then say "- shellcheck clean"; else
    cat "$OUT/shellcheck.log" | tee -a "$REPORT"
    fail "shellcheck"
  fi
else
  say "- shellcheck not installed: skipped"
fi

stage "python simulations"
if "$PY" -c "import numpy, scipy, matplotlib" 2>/dev/null; then
  mkdir -p "$OUT/sim"
  for f in python-simulation/*.py; do
    if (cd "$OUT/sim" && MPLBACKEND=Agg MPLCONFIGDIR="$OUT/sim/.mpl" \
      "$PY" -W error::RuntimeWarning "$ROOT/$f" >"$OUT/sim/$(basename "$f").log" 2>&1); then
      say "- $f: ok"
    else
      tail -5 "$OUT/sim/$(basename "$f").log" | tee -a "$REPORT"
      fail "$f"
    fi
  done
else
  say "- numpy/scipy/matplotlib missing: skipped (pip install -r python-simulation/requirements.txt)"
fi

stage "compile"
if [[ $FAST == 1 ]]; then LIST=ci/fast-projects.txt; else LIST=projects.txt; fi
PROJECTS=()
while IFS= read -r line; do PROJECTS+=("$line"); done < <(sed 's/#.*//; s/[[:space:]]*$//; /^$/d' "$LIST")
say "- ${#PROJECTS[@]} projects from $LIST"
if [[ $FAILED == 0 || -n "${COMPILE_ANYWAY:-}" ]]; then
  bash ci/compile.sh "$OUT/compile.tsv" "$OUT/logs" "${PROJECTS[@]}"
  passed=$(awk -F'\t' '$2=="pass"' "$OUT/compile.tsv" | wc -l | tr -d ' ')
  say "- built $passed/${#PROJECTS[@]}"
  while IFS=$'\t' read -r dir status _; do
    if [[ $status != pass ]]; then
      fail "$dir (log: .data/ci/$RUN_ID/logs/$(echo "$dir" | tr '/' '__').log)"
      grep -m3 -E "error:|Error" "$OUT/logs/$(echo "$dir" | tr '/' '__').log" | sed 's/^/    /' | tee -a "$REPORT"
    fi
  done <"$OUT/compile.tsv"
else
  say "- skipped: an earlier stage failed"
fi

say ""
if [[ $FAILED == 0 ]]; then say "**Result: PASS**"; else say "**Result: FAIL**"; fi
say "Report: .data/ci/$RUN_ID/report.md"
exit $FAILED
