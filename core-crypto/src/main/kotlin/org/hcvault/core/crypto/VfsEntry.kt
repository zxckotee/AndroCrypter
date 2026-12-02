package org.hcvault.core.crypto

/** Single directory entry from native VFS. */
data class VfsEntry(
    val name: String,
    val isDirectory: Boolean,
    val sizeBytes: Long,
)