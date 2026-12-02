# Customer acceptance checklist (PROD)

Mark each item **PASS** / **FAIL** / **N/A** before Play production rollout.

## Install and build

- [ ] `bundleRelease` (or signed APK) installs on **arm64** device (Android 9+)
- [ ] `versionName` / `versionCode` match release notes
- [ ] No debug keystore in production build

## Open volume (userspace)

- [ ] Pick `.hc` via SAF, enter password, unlock succeeds
- [ ] Wrong password shows clear error (no crash)
- [ ] PIM volume opens when PIM set in UI
- [ ] Keyfile volume opens with matching keyfiles
- [ ] Hidden volume opens when “hidden only” selected
- [ ] Oracle quick matrix: host `hcvault_volume_tests` PASS

## Browse

- [ ] Root lists files on fixture with `README.TXT` (or equivalent)
- [ ] Enter subdirectory and return
- [ ] Open/read small text file or export via Share/Save
- [ ] exFAT volume from desktop: root listing works (if available)
- [ ] NTFS volume: UI explains mount mode required (no silent failure)

## Create volume

- [ ] Create new file-hosted volume (size, AES/SHA-512, FAT) via app wizard
- [ ] Re-open created volume on same device
- [ ] Optional: open same file on desktop VeraCrypt

## Mount (Magisk hardware or Stage 2 emulator)

- [ ] Magisk grant → Home shows Magisk version
- [ ] Mount still **disabled** until `MountedModeSupport.IMPLEMENTED` OR mount e2e PASS
- [ ] Deny root → userspace open still works

## Security / compliance

- [ ] Password not visible in `adb logcat` during unlock
- [ ] `allowBackup=false` in manifest
- [ ] Privacy policy URL live (see [play-release.md](play-release.md))
- [ ] [NOTICE](../NOTICE) and [licenses.md](licenses.md) shipped in repo

## Play Console (operator)

- [ ] Internal testing track uploaded
- [ ] Pre-launch report: no blocking crashes
- [ ] Data safety form completed
- [ ] Store listing + screenshots reflect userspace-first positioning

**Sign-off:** _______________ **Date:** _______________