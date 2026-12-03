#!/usr/bin/env bash
# Build release APK and populate hcvault-handoff/ for the customer.
set -euo pipefail
source "$(dirname "$0")/lib.sh"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
HANDOFF="${1:-$ROOT/hcvault-handoff}"
mkdir -p "$HANDOFF"

"$(dirname "$0")/ensure-debug-keystore.sh"
./gradlew --no-daemon :app:assembleRelease

APK="$ROOT/app/build/outputs/apk/release/app-release.apk"
[[ -f "$APK" ]] || die "missing $APK"

cp -f "$APK" "$HANDOFF/app-release.apk"
cp -f "$ROOT/testdata/fixtures/aes-sha512-fat12.hc" "$HANDOFF/DEMO.hc"
cp -f "$ROOT/NOTICE" "$HANDOFF/LICENSE-NOTICE.txt"
cp -f "$ROOT/docs/customer-handoff.md" "$HANDOFF/README.md"
cp -f "$ROOT/docs/acceptance-checklist.md" "$HANDOFF/ACCEPTANCE.md"

cat >"$HANDOFF/MOUNT_MODE.txt" <<'EOF'
Kernel mount (Magisk) is NOT enabled in this delivery.
Userspace open/browse/create is fully supported without root.
EOF

echo "handoff ready: $HANDOFF"
ls -la "$HANDOFF"