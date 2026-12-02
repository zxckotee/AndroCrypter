package org.hcvault.core.storage

import android.content.Context
import android.net.Uri
import dagger.hilt.android.qualifiers.ApplicationContext
import javax.inject.Inject
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.hcvault.core.common.VaultError
import org.hcvault.core.common.VaultResult

class KeyfileIo @Inject constructor(
    @ApplicationContext private val context: Context,
) {
    suspend fun readAll(uris: List<Uri>): VaultResult<List<ByteArray>> = withContext(Dispatchers.IO) {
        if (uris.isEmpty()) {
            return@withContext VaultResult.Ok(emptyList())
        }
        val out = mutableListOf<ByteArray>()
        for (uri in uris) {
            try {
                val bytes = context.contentResolver.openInputStream(uri)?.use { it.readBytes() }
                    ?: return@withContext VaultResult.Err(VaultError.Io("keyfile"))
                if (bytes.isEmpty()) {
                    return@withContext VaultResult.Err(VaultError.Io("keyfile"))
                }
                out += bytes
            } catch (_: Exception) {
                return@withContext VaultResult.Err(VaultError.Io("keyfile"))
            }
        }
        VaultResult.Ok(out)
    }
}