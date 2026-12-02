# Release security checklist

Derived from [threat-model.md](threat-model.md). Complete before tagging a PROD release.

## App process

- [ ] Passwords/PIM/keyfiles only in `SecretChars`; wiped after use
- [ ] No password in `Log` / `HcLog` at info level
- [ ] `EncryptedSharedPreferences` for non-secrets only
- [ ] `android:allowBackup="false"` ([AndroidManifest.xml](../app/src/main/AndroidManifest.xml))

## Native / JNI

- [ ] R8 keeps JNI classes (`consumer-rules.pro`)
- [ ] Release build tested: open volume, browse, close
- [ ] ELF 16 KiB alignment gate (`scripts/ci/check-elf-alignment.sh`) on release libs

## Mounted mode (when enabled)

- [ ] Password to `hcvault-mountd` only via `--password-fd` / pipe
- [ ] `cleanup` on unmount and app upgrade path documented
- [ ] Daemon binary shipped from app package (hash/path verification)

## CI secrets

- [ ] `TEST_VOLUME_PASSWORD` only for committed fixtures; oracle passwords ephemeral in `/tmp/oracle`
- [ ] Signing secrets (`HCVAULT_STORE_*`) in GitHub Actions secrets, not in repo