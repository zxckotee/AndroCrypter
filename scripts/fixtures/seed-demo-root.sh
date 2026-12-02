#!/usr/bin/env bash
# Add README.TXT to the committed FAT fixture via native VFS (host only).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
FIXTURE="${1:-$ROOT/testdata/fixtures/aes-sha512-fat12.hc}"
[[ -f "$FIXTURE" ]] || { echo "missing fixture: $FIXTURE"; exit 1; }
[[ -n "${TEST_VOLUME_PASSWORD:-}" ]] || { echo "TEST_VOLUME_PASSWORD required"; exit 1; }

BUILD="$ROOT/native/build-ci"
cmake -S "$ROOT/native" -B "$BUILD" -DCMAKE_BUILD_TYPE=Debug -DHCVAULT_BUILD_TESTS=OFF
cmake --build "$BUILD" -j"$(nproc)" --target hcvault-vfs-digest hcvault_volume_tests 2>/dev/null || \
  cmake --build "$BUILD" -j"$(nproc)"

TMP="$(mktemp)"
cp "$FIXTURE" "$TMP"
export HCVAULT_FIXTURE="$TMP"
"$BUILD/hcvault-vfs-digest" --volume "$TMP" --password-env TEST_VOLUME_PASSWORD --put README.TXT --data "HCVault PROD demo" 2>/dev/null || {
  echo "hcvault-vfs-digest unavailable; use vfs_smoke pattern manually"
  exit 2
}
cp "$TMP" "$FIXTURE"
rm -f "$TMP"
echo "seeded README.TXT into $FIXTURE"