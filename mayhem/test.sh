#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's GLib unit tests (tests/*.c, built by build.sh with normal flags in mayhem/build-tests).
# Each binary is run in TAP mode; every "ok"/"not ok" line is one asserted test case.
T="$SRC/mayhem/build-tests/tests"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
passed=0; failed=0; skipped=0
for t in testcommon test-context test-ref-utils test-locale-utils test-dbus-utils; do
  if [ ! -x "$T/$t" ]; then echo "missing $T/$t (build.sh bug)" >&2; failed=$((failed+1)); continue; fi
  out=$(cd "$scratch" && HOME="$scratch" XDG_RUNTIME_DIR="$scratch" G_TEST_SRCDIR="$SRC/tests" \
        G_TEST_BUILDDIR="$T" G_DEBUG=gc-friendly "$T/$t" --tap 2>&1); rc=$?
  echo "$out" | grep -E '^(ok|not ok) ' | sed "s|^|$t: |"
  p=$(echo "$out" | grep -E '^ok ' | grep -vc '# SKIP')
  s=$(echo "$out" | grep -E '^ok ' | grep -c '# SKIP')
  f=$(echo "$out" | grep -cE '^not ok ')
  plan=$(echo "$out" | grep -oE '^1\.\.[0-9]+' | head -1 | cut -d. -f3)
  # a binary that crashed, exited non-zero, or ran fewer cases than its TAP plan counts as a failure
  if [ "$rc" -ne 0 ] || [ -z "$plan" ] || [ $((p+s+f)) -ne "$plan" ]; then
    echo "$t: rc=$rc plan=${plan:-none} ran=$((p+s+f))" >&2; f=$((f+1)); fi
  passed=$((passed+p)); failed=$((failed+f)); skipped=$((skipped+s))
done
emit_ctrf "glib-tap" "$passed" "$failed" "$skipped"
