# Google Play release operator guide

HCVault package: `org.hcvault.app`. This checklist is for humans operating Play Console; the app repo
holds technical build steps.

## Build artifact

```bash
export ANDROID_HOME=…
# Upload key only on secure workstation or CI secret (see app/build.gradle.kts)
./gradlew bundleRelease
# Output: app/build/outputs/bundle/release/app-release.aab
```

Local smoke (optional):

```bash
bundletool build-apks --bundle=app-release.aab --output=/tmp/hcvault.apks --mode=universal
bundletool install-apks --apks=/tmp/hcvault.apks
```

## Play App Signing

1. Create app in Play Console → enable **Play App Signing**.
2. Register **upload key** (CI or release engineer); never commit `.jks`.
3. First upload: `.aab` from `bundleRelease`.

## Store listing (suggested copy points)

- **Short:** Open VeraCrypt-compatible volumes on Android without sending passwords to the cloud.
- **Feature bullets:** SAF open; in-app file browser (FAT/exFAT); optional Magisk mount (root).
- **Not affiliated** with VeraCrypt / IDRIX (see [NOTICE](../NOTICE)).

## Data safety (typical answers for HCVault)

| Question | Answer |
| --- | --- |
| Collects data? | No account; no analytics required by app code |
| Data encrypted in transit | N/A (no server) |
| Data encrypted on device | User volumes are encrypted; passwords only in memory |
| Users can request deletion | Uninstall |

Adjust if you add crash reporting later.

## Privacy policy

Host a stable HTTPS URL (customer-owned). Minimum sections:

- No collection of volume passwords or contents
- Files accessed only via user-selected SAF URIs
- Optional root/mount features and Magisk visibility
- Contact email

Reference the URL in Play Console and optionally in-app (Settings → Legal).

## Content rating

Complete IARC questionnaire; declare **encryption** / security utility category.

## Tracks

1. **Internal testing** — team + customer UAT ([acceptance-checklist.md](acceptance-checklist.md)).
2. **Closed / open testing** — optional wider beta.
3. **Production** — after checklist sign-off.

## Pre-launch report

Fix ANRs/crashes on reference devices before promoting to production.

## Version policy

- `versionCode` monotonic integer in [`app/build.gradle.kts`](../app/build.gradle.kts).
- `versionName` semver for customer-facing releases (e.g. `1.0.0` first PROD).