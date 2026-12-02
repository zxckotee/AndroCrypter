#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
"$(dirname "$0")/ensure-debug-keystore.sh"
./gradlew --no-daemon bundleRelease
cp -f app/build/outputs/bundle/release/app-release.aab "${ART:-$ROOT/artifacts}/app-release.aab" 2>/dev/null || \
  cp -f app/build/outputs/bundle/release/app-release.aab "$ROOT/artifacts/app-release.aab"
echo "aab: artifacts/app-release.aab"