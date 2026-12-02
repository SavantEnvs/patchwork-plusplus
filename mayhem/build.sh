#!/usr/bin/env bash
# mayhem/build.sh — build the patchwork-plusplus fuzz harnesses (sanitized + SanCov), their
# standalone reproducers, and the functional self-test (normal flags). Offline and re-runnable:
# Eigen comes from the image (apt libeigen3-dev, -DUSE_SYSTEM_EIGEN3=ON), nothing is fetched.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX

cd "$SRC"
FUZZ_BUILD=mayhem/build-fuzz
TEST_BUILD=mayhem/build-test

# 1) Upstream's CMake build of the three static libs (common, patchworkpp, patchwork classic),
#    with the sanitizers, SanCov and DWARF 3. (Upstream forces CMAKE_BUILD_TYPE=Release.)
cmake -S cpp -B "$FUZZ_BUILD" -G Ninja -DUSE_SYSTEM_EIGEN3=ON \
  -DCMAKE_CXX_FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
cmake --build "$FUZZ_BUILD" -j"$MAYHEM_JOBS"

LIBS=("$FUZZ_BUILD/patchwork/libground_seg_classic.a"
      "$FUZZ_BUILD/patchworkpp/libground_seg_cores.a"
      "$FUZZ_BUILD/common/libground_seg_common.a")
INC=(-I/usr/include/eigen3 -Icpp/common/include -Icpp/patchworkpp/include -Icpp/patchwork/include -Imayhem)
CXXF=(-std=c++20 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS)

# 2) Harnesses: libFuzzer binary + standalone reproducer each, LSan off.
$CXX "${CXXF[@]}" -c mayhem/lsan_off.cc -o "$FUZZ_BUILD/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$FUZZ_BUILD/standalone_main.o"
for h in fuzz_patchworkpp fuzz_patchwork fuzz_patchworkpp_params; do
  $CXX "${CXXF[@]}" "${INC[@]}" -fsanitize=fuzzer-no-link -c "mayhem/$h.cpp" -o "$FUZZ_BUILD/$h.o"
  $CXX "${CXXF[@]}" $LIB_FUZZING_ENGINE "$FUZZ_BUILD/$h.o" "$FUZZ_BUILD/lsan_off.o" "${LIBS[@]}" \
    -o "/mayhem/$h"
  $CXX "${CXXF[@]}" "$FUZZ_BUILD/$h.o" "$FUZZ_BUILD/standalone_main.o" "$FUZZ_BUILD/lsan_off.o" \
    "${LIBS[@]}" -o "/mayhem/$h-standalone"
done

# 3) Functional self-test with upstream's NORMAL flags (Release), plus upstream's smoke test.
cmake -S cpp -B "$TEST_BUILD" -G Ninja -DUSE_SYSTEM_EIGEN3=ON -DBUILD_PATCHWORK_TESTS=ON \
  -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build "$TEST_BUILD" -j"$MAYHEM_JOBS"
$CXX -std=c++20 -O2 $COVERAGE_FLAGS "${INC[@]}" mayhem/selftest.cpp \
  "$TEST_BUILD/patchwork/libground_seg_classic.a" "$TEST_BUILD/patchworkpp/libground_seg_cores.a" \
  "$TEST_BUILD/common/libground_seg_common.a" -o "$TEST_BUILD/pwpp_selftest"
