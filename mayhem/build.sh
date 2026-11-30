#!/usr/bin/env bash
#
# mayhem/build.sh — build Decker's fuzz harnesses and the lilt interpreter its test suite runs.
#
# Decker's interpreter (c/lil.h) and document model (c/dom.h) are header-only single-translation-unit
# code, so each harness in mayhem/harnesses/ #includes them and is compiled in one go with
# $SANITIZER_FLAGS: the project code is instrumented along with the harness.
# Outputs (all under the gitignored c/build/):
#   c/build/fuzz/fuzz_<t>             libFuzzer targets (one per mayhem/Mayhemfile_<t>)
#   c/build/fuzz/fuzz_<t>-standalone  run-once reproducers
#   c/build/lilt                      upstream's `make lilt`, normal flags, for mayhem/test.sh
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
VERSION="$(cat VERSION)"
# Upstream's Linux flags (Makefile), minus warnings.
STD_FLAGS=(-std=c99 -D_BSD_SOURCE -D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L -w -O1 -Ic "-DVERSION=\"$VERSION\"")

# 1) Upstream's own build of the lilt CLI with its normal flags (the functional-test oracle).
#    `make lilt` also generates c/resources.h via c/build/ra; sdl2-config is not needed for lilt.
make -j"$MAYHEM_JOBS" lilt COMPILER="$CC" EXTRA_FLAGS="$COVERAGE_FLAGS" SDL= 

# 2) Fuzz harnesses, twice each: libFuzzer + standalone run-once reproducer.
OUT=c/build/fuzz
mkdir -p "$OUT"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.c -o "$OUT/lsan_off.o"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -w -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
for t in lil deck gif parse xmlcsv datablock wav; do
  extra=()
  [ "$t" = wav ] && extra=(-Dmain=lilt_main)
  # shellcheck disable=SC2086
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "${STD_FLAGS[@]}" "${extra[@]}" \
      "mayhem/harnesses/fuzz_$t.c" "$OUT/lsan_off.o" -lm -o "$OUT/fuzz_$t"
  # shellcheck disable=SC2086
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS "${STD_FLAGS[@]}" "${extra[@]}" \
      "mayhem/harnesses/fuzz_$t.c" "$OUT/standalone_main.o" "$OUT/lsan_off.o" -lm -o "$OUT/fuzz_$t-standalone"
done
ls -la "$OUT"
