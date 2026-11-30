#!/usr/bin/env bash
#
# mayhem/test.sh — RUN Decker's own Lil test suite (upstream `make test`) against the lilt
# interpreter mayhem/build.sh built. exit 0 = pass. PATCH-grade oracle: after an agent patches the source, the grader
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

LILT="$SRC/c/build/lilt"
if [ ! -x "$LILT" ]; then echo "missing $LILT — run mayhem/build.sh first" >&2; emit_ctrf "lil-tests" 0 1; exit 1; fi
passed=0; failed=0
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
ok()  { passed=$((passed+1)); }
bad() { failed=$((failed+1)); echo "FAIL: $*"; }

# 1) scripts/test_interpreter.sh's golden tests, one CTRF test each: tests/X.lil must print exactly
#    tests/X.out with an empty stderr, or print exactly tests/X.err on stderr.
for f in tests/*.lil; do
  b="${f%.lil}"
  "$LILT" "$f" >"$tmp/out" 2>"$tmp/err"; ec=$?
  if [ -f "$b.out" ]; then
    if [ $ec -eq 0 ] && [ ! -s "$tmp/err" ] && cmp -s "$tmp/out" "$b.out"; then ok; else bad "$f"; diff --strip-trailing-cr "$b.out" "$tmp/out" | head -5; fi
  elif [ -f "$b.err" ]; then
    if diff -q --strip-trailing-cr "$tmp/err" "$b.err" >/dev/null; then ok; else bad "$f (stderr mismatch)"; fi
  else
    bad "$f (no reference file)"
  fi
done

# 2) The DOM suites `make test` runs: each asserts its own results and prints a final success line.
dom_test() { # <script> <expected last line>
  "$LILT" "$1" >"$tmp/out" 2>"$tmp/err"; ec=$?
  if [ $ec -eq 0 ] && [ ! -s "$tmp/err" ] && grep -qxF "$2" "$tmp/out"; then ok; else bad "$1"; tail -5 "$tmp/out" "$tmp/err"; fi
}
dom_test tests/dom/arrays.lil         "all array tests passed."
dom_test tests/dom/images.lil         "all image tests passed."
dom_test tests/dom/domtests.lil       "all dom tests passed."
dom_test tests/dom/test_roundtrip.lil "all roundtrip tests passed."
dom_test tests/puzzles/weeklychallenge.lil "all integration tests passed."

emit_ctrf "lil-tests" "$passed" "$failed"
