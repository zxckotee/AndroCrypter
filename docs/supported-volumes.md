# Supported volumes (PROD matrix)

HCVault is an independent client compatible with file-hosted VeraCrypt volumes (`.hc`). This document
is the customer-facing support contract; native interop is validated against the VeraCrypt CLI
oracle matrix (`scripts/fixtures/make-oracle-matrix.sh`).

## Encryption (normal volumes)

| Category | Supported |
| --- | --- |
| Volume type | Normal, hidden (separate header slot) |
| Ciphers (EA) | AES, Serpent, Twofish, Camellia, Kuznyechik, and cascades listed in oracle `full` mode |
| PRF / hash | SHA-512, SHA-256, Whirlpool, BLAKE2s, Streebog |
| PIM | Yes |
| Keyfiles | Yes (order-independent pool; empty keyfiles rejected) |
| Backup header | Read with `VC_OPEN_TRY_BACKUP` when primary header fails |
| Read-only open | Yes |

Interop reference: [`make-oracle-matrix.sh`](../scripts/fixtures/make-oracle-matrix.sh) `quick` (PR CI)
and `full` (nightly).

## Filesystem inside the decrypted area

| FS | Userspace (no root) | Kernel mount (Magisk) |
| --- | --- | --- |
| FAT12/16/32 | Browse, read files, import to root (FAT write limited) | Planned via `hcvault-mountd` |
| exFAT | Browse and read (native `vfs_exfat`) | Planned via mount |
| NTFS | **Not supported** in userspace — use mount mode or reformat on desktop | Planned via mount |

## Product modes

1. **Default (Play SKU):** SAF → decrypt → native VFS inside the app. No `su` required.
2. **Mounted mode (optional):** Magisk + libsu `RootService` → `hcvault-mountd` (FUSE → loop → mount).
   Described in [magisk-testing.md](magisk-testing.md) and [threat-model.md](threat-model.md).

## Out of scope (first PROD)

- Argon2 KDF volumes (disabled at build: `VC_DCS_DISABLE_ARGON2`)
- System encryption / boot encryption
- VeraCrypt GUI feature parity (traveller mode, EMV token, etc.)
- Official affiliation with IDRIX / VeraCrypt trademark

## Verification

| Gate | Command |
| --- | --- |
| Fixture smoke | `TEST_VOLUME_PASSWORD=… scripts/fixtures/generate-fixtures.sh --verify` |
| Native tests | `bash scripts/ci/run-native-tests.sh` |
| Oracle quick | `bash scripts/native/run-oracle-quick.sh` |
| Oracle full | Nightly [`.github/workflows/ci-nightly.yml`](../.github/workflows/ci-nightly.yml) |