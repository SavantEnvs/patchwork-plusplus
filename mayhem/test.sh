#!/usr/bin/env bash
# mayhem/test.sh — RUN the functional checks mayhem/build.sh built (normal flags):
#  * upstream's classic-Patchwork smoke test (cpp/patchwork/tests/smoke_test.cpp), and
#  * mayhem/selftest.cpp on the six KITTI scans in data/: per-scan ground/non-ground counts for
#    Patchwork++ (fresh and sequential) and classic Patchwork, diffed line-by-line against the
#    known answers in mayhem/selftest_expected.txt.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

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

B=mayhem/build-test
for f in "$B/patchwork/patchwork_smoke" "$B/pwpp_selftest"; do
  [ -x "$f" ] || { echo "missing $f — run mayhem/build.sh first" >&2; emit_ctrf patchwork-known-answer 0 1; exit 1; }
done

passed=0; failed=0
if "$B/patchwork/patchwork_smoke" | grep -qx 'patchwork smoke: ok'; then
  passed=$((passed+1)); echo "PASS patchwork_smoke"
else
  failed=$((failed+1)); echo "FAIL patchwork_smoke"
fi

actual=$("$B/pwpp_selftest" data/000000.bin data/000001.bin data/000002.bin data/000003.bin data/000004.bin data/000005.bin 2>&1)
while IFS= read -r want; do
  [ -n "$want" ] || continue
  if grep -qxF -- "$want" <<<"$actual"; then
    passed=$((passed+1)); echo "PASS $want"
  else
    failed=$((failed+1)); echo "FAIL expected: $want"
  fi
done < mayhem/selftest_expected.txt
[ "$failed" -eq 0 ] || { echo "--- actual output:"; echo "$actual"; }

emit_ctrf patchwork-known-answer "$passed" "$failed"
