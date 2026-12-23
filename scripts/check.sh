#!/usr/bin/env bash
# The full check (replaces the CI workflow; no GitHub Actions). Run via `agent-check`.
# Host tests (plain and ASan/UBSan), cppcheck, the discovery fixture gate, then
# every build env; the flash-size
# budget (scripts/check_flash_size.py) is enforced by each `pio run`.
# d1_mini builds first and alone: after a platformio.ini change the first pio run
# wipes .pio/build. Then the host tests run beside the other builds, BUILDS at a
# time with JOBS compile jobs each; output is shown per part, once it is done.
set -euo pipefail
cd "$(dirname "$0")/.."

ENVS=(
  d1_mini
  ci-extended-frame
  ci-enhanced-resolution
  ci-ds18x20-sensor
  ci-ds18x20-troom
  ci-poweron-when-changing-mode
  ci-continue-without-mqtt
  ci-custom-payloads
  ci-ha-discovery
  ci-ha-discovery-outdoor
  ci-config-defaults
  ci-all-options
)
FIXTURES=(test/fixtures/discovery test/fixtures/discovery_all)

BUILDS=${BUILDS:-3}
JOBS=${JOBS:-3}

LOGS="$(mktemp -d)"
NEG_LOG="$LOGS/neg.log"
trap 'rm -r "$LOGS"' EXIT

step() { printf '\n==== %s ====\n' "$*"; }

TC="$HOME/.claude/bin/tc"
if [ -x "$TC" ]; then
  step "shared toolchain spec (maintainer host only)"
  "$TC" check .
fi

step "drop committed discovery fixtures (so a stale one shows as a deletion)"
rm -f test/fixtures/discovery/*.txt test/fixtures/discovery_all/*.txt

# A checkout without the gitignored src/config_defaults.h has no OTA password,
# which src/support.h now refuses; opt out for the check's d1_mini build only.
D1_FLAGS=""
if [ ! -f src/config_defaults.h ]; then
  D1_FLAGS="-D ALLOW_EMPTY_OTA_PASSWORD"
fi

step "pio run -e d1_mini"
PLATFORMIO_BUILD_FLAGS="$D1_FLAGS" pio run -e d1_mini

# The two native envs write the same fixtures, so this part stays in order.
host_checks() {
  step "pio test -e native"
  pio test -e native

  step "pio test -e native-san (AddressSanitizer + UBSan)"
  pio test -e native-san

  step "cppcheck over lib/mhi_pure and src"
  # PROGMEM is an Arduino macro cppcheck cannot see. --inline-suppr honours the
  # reasoned suppressions in the source; any other finding fails the check.
  cppcheck --enable=warning,performance,portability --inline-suppr \
    --error-exitcode=1 -q --std=c++17 -DPROGMEM= -I lib/mhi_pure -I src \
    lib/mhi_pure src

  step "discovery fixtures match the code"
  git diff --exit-code -- "${FIXTURES[@]}"
  test -z "$(git status --porcelain -- "${FIXTURES[@]}")"
}

build_env() {
  step "pio run -e $1"
  pio run -j "$JOBS" -e "$1"
}

ota_guard() {
  step "an empty OTA_PASSWORD must not build (neg-empty-ota-password)"
  if pio run -j "$JOBS" -e neg-empty-ota-password >"$NEG_LOG" 2>&1; then
    cat "$NEG_LOG"
    echo "FAIL: a build with an empty OTA_PASSWORD succeeded; the guard in src/support.h is gone" >&2
    return 1
  fi
  grep -q "OTA_PASSWORD is empty" "$NEG_LOG" || {
    cat "$NEG_LOG"
    echo "FAIL: neg-empty-ota-password failed, but not on the OTA_PASSWORD guard" >&2
    return 1
  }
  echo "refused as expected"
}

# Each part is its own shell with errexit; a function called with `|| ...` would lose it.
part() {
  local name=$1 rc; shift
  set +e
  (set -e; "$@") >"$LOGS/$name.log" 2>&1
  rc=$?
  set -e
  cat "$LOGS/$name.log"
  [ "$rc" -eq 0 ] || { echo "FAIL: $name (exit $rc)" >&2; echo "$name" >>"$LOGS/failed"; }
}

part host host_checks &
for e in "${ENVS[@]:1}"; do
  while [ "$(jobs -rp | wc -l)" -gt "$BUILDS" ]; do wait -n; done
  part "$e" build_env "$e" &
done
while [ "$(jobs -rp | wc -l)" -gt "$BUILDS" ]; do wait -n; done
part neg-empty-ota-password ota_guard &
wait

if [ -s "$LOGS/failed" ]; then
  printf '\nCHECK FAILED: %s\n' "$(paste -sd' ' "$LOGS/failed")" >&2
  exit 1
fi

printf '\nCHECK OK: native tests, fixture gate, %d env builds, OTA guard\n' "${#ENVS[@]}"
