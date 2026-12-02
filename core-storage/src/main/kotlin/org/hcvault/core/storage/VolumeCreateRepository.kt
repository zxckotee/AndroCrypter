package org.hcvault.core.storage

import android.content.Context
import android.net.Uri
import dagger.hilt.android.qualifiers.ApplicationContext
import java.io.File
import java.util.UUID
import javax.inject.Inject
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.hcvault.core.common.SecretChars
import org.hcvault.core.common.VaultError
import org.hcvault.core.common.VaultResult
import org.hcvault.core.crypto.VolumeCreateEngine

class VolumeCreateRepository @Inject constructor(
    @ApplicationContext private val context: Context,
    private val createEngine: VolumeCreateEngine,
) {
    suspend fun createVolume(
        destUri: Uri,
        password: SecretChars,
        pim: Int,
        sizeBytes: Long,
    ): VaultResult<Unit> = withContext(Dispatchers.IO) {
        val cache = File(context.cacheDir, "create-${UUID.randomUUID()}.hc")
        when (val created = createEngine.createFatVolume(cache.absolutePath, password, pim, sizeBytes)) {
            is VaultResult.Err -> return@withContext created
            is VaultResult.Ok -> Unit
        }
        try {
            context.contentResolver.openOutputStream(destUri, "wt")?.use { out ->
                cache.inputStream().use { it.copyTo(out) }
            } ?: return@withContext VaultResult.Err(VaultError.Io("write"))
            VaultResult.Ok(Unit)
        } finally {
            cache.delete()
        }
    }
}