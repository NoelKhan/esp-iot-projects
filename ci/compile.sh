#!/usr/bin/env bash
# Compile PlatformIO projects (build only, no hardware).
# Usage: ci/compile.sh <results.tsv> <logdir> <project-dir>...
# Each project builds its default_envs. Writes "dir<TAB>pass|fail<TAB>seconds" lines.
set -uo pipefail
results=$1; logdir=$2; shift 2
mkdir -p "$logdir"
PIO=${PIO:-pio}
for dir in "$@"; do
  dir=${dir%/}
  log="$logdir/$(echo "$dir" | tr '/' '__').log"
  build_dir=$(mktemp -d "${TMPDIR:-/tmp}/esp-build.XXXXXX")
  start=$(date +%s)
  if PLATFORMIO_BUILD_DIR="$build_dir" "$PIO" run -d "$dir" >"$log" 2>&1; then
    status=pass
  else
    status=fail
  fi
  rm -rf "$build_dir"
  secs=$(( $(date +%s) - start ))
  printf '%s\t%s\t%s\n' "$dir" "$status" "$secs" >>"$results"
  printf '%-55s %s (%ss)\n' "$dir" "$status" "$secs"
done
