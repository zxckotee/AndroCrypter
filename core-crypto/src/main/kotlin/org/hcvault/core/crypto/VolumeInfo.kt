package org.hcvault.core.crypto

/** Native `vc_info` + decrypted-area filesystem probe. */
data class VolumeInfo(
    val cipherName: String,
    val prfName: String,
    val hidden: Boolean,
    val readonly: Boolean,
    val filesystemKind: VolumeFilesystemKind,
)

enum class VolumeFilesystemKind {
    Unknown,
    Fat,
    ExFat,
    Ntfs,
}