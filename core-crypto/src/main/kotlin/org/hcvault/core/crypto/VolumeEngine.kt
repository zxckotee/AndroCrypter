package org.hcvault.core.crypto

import org.hcvault.core.common.SecretChars
import org.hcvault.core.common.VaultResult

/** Credentials for opening a volume. Wiped by the engine after key derivation. */
class VolumeCredentials(
    val password: SecretChars,
    val pim: Int = 0,
    val keyfiles: List<ByteArray> = emptyList(),
    val headerMode: VolumeHeaderMode = VolumeHeaderMode.Auto,
    val tryBackupHeader: Boolean = true,
)

/** Narrow contract between Kotlin and the native volume layer; implemented over JNI in a later PR. */
interface VolumeEngine {
    suspend fun open(fd: Int, credentials: VolumeCredentials): VaultResult<VolumeSession>
}

interface VolumeSession : AutoCloseable {
    val dataSizeBytes: Long
    val info: VolumeInfo?
    suspend fun read(offset: Long, length: Int): VaultResult<ByteArray>
    suspend fun listDirectory(path: String): VaultResult<List<VfsEntry>>
    suspend fun readFile(path: String, maxBytes: Long = MAX_READ_BYTES): VaultResult<ByteArray>

    companion object {
        const val MAX_READ_BYTES = 32L * 1024L * 1024L
    }
}
