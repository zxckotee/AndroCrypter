# Customer handoff (sideload APK)

## Deliverable

- `app-release.apk` — install on **arm64** Android 9+ (API 28+).
- `DEMO.hc` — VeraCrypt-compatible test volume (optional).
- Demo password: communicate out-of-band (same as `TEST_VOLUME_PASSWORD` used to generate fixtures).

## Quick test (3 steps)

1. Install APK: `adb install -r app-release.apk`
2. Open **HCVault** → **Open volume** → pick `DEMO.hc` → enter password.
3. **Browse** → tap `README.TXT` → Share or verify content.

## Supported in this build

- Userspace decrypt and file browser (FAT / exFAT root; FAT subfolders).
- Create new FAT-hosted `.hc` from the app.
- Open with password, PIM, keyfiles, hidden/normal header mode.

## Mount (kernel / Magisk)

**Not included in this customer build** — userspace mode is the supported path without root.
For NTFS volumes, the app shows a message that kernel mount is required (planned Magisk path).

## Acceptance

See [acceptance-checklist.md](acceptance-checklist.md). Google Play items are **N/A**.