package org.hcvault.core.crypto

import android.os.ParcelFileDescriptor
import java.io.File
import javax.inject.Inject
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.hcvault.core.common.SecretChars
import org.hcvault.core.common.VaultResult
import org.hcvault.core.crypto.internal.NativeVolume

class VolumeCreateEngine @Inject constructor() {

    suspend fun createFatVolume(
        filePath: String,
        password: SecretChars,
        pim: Int,
        sizeBytes: Long,
    ): VaultResult<Unit> = withContext(Dispatchers.IO) {
        val passwordBytes = password.toUtf8Bytes()
        try {
            val createStatus = NativeVolume.nativeCreateFile(
                filePath,
                passwordBytes,
                pim,
                sizeBytes,
                /* VC_PRF_SHA512 */ 1,
                0L,
            )
            if (createStatus != 0) {
                return@withContext VaultResult.Err(mapStatus(createStatus))
            }
            val file = File(filePath)
            val pfd = ParcelFileDescriptor.open(file, ParcelFileDescriptor.MODE_READ_WRITE)
            try {
                val handle = NativeVolume.nativeOpen(pfd.fd, passwordBytes, pim, null, 0, true)
                if (handle <= 0) {
                    return@withContext mapNativeOpenResult(handle).let { opened ->
                        when (opened) {
                            is VaultResult.Err -> opened
                            else -> VaultResult.Err(org.hcvault.core.common.VaultError.Internal("open after create"))
                        }
                    }
                }
                val fmt = NativeVolume.nativeFormatFat12(handle)
                NativeVolume.nativeClose(handle)
                if (fmt != 0) {
                    return@withContext VaultResult.Err(mapStatus(fmt))
                }
            } finally {
                pfd.close()
            }
            VaultResult.Ok(Unit)
        } finally {
            passwordBytes.fill(0)
        }
    }
}