#!/usr/bin/env bash
# Add README.TXT to the committed FAT fixture via native VFS (host only).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
FIXTURE="${1:-$ROOT/testdata/fixtures/aes-sha512-fat12.hc}"
[[ -f "$FIXTURE" ]] || { echo "missing fixture: $FIXTURE"; exit 1; }
[[ -n "${TEST_VOLUME_PASSWORD:-}" ]] || { echo "TEST_VOLUME_PASSWORD required"; exit 1; }

BUILD="$ROOT/native/build-ci"
cmake -S "$ROOT/native" -B "$BUILD" -DCMAKE_BUILD_TYPE=Debug -DHCVAULT_BUILD_TESTS=OFF
cmake --build "$BUILD" -j"$(nproc)" --target hcvault-seed-root-file

TMP="$(mktemp)"
PW="$(mktemp)"
cp "$FIXTURE" "$TMP"
trap 'rm -f "$TMP" "$PW"' EXIT
printf '%s' "$TEST_VOLUME_PASSWORD" >"$PW"

"$BUILD/hcvault-seed-root-file" \
  --volume "$TMP" \
  --password-file "$PW" \
  --basename README.TXT \
  --data "HCVault PROD demo"

cp "$TMP" "$FIXTURE"
echo "seeded README.TXT into $FIXTURE"