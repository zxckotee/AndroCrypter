package org.hcvault.core.mount

import android.content.Context
import dagger.hilt.android.qualifiers.ApplicationContext
import java.io.File
import javax.inject.Inject
import javax.inject.Singleton

/**
 * Resolves the packaged `hcvault-mountd` binary for Magisk mount mode.
 * Place per-ABI binaries under `assets/mountd/<abi>/hcvault-mountd` when built by CI.
 */
@Singleton
class MountDaemonLocator @Inject constructor(
    @ApplicationContext private val context: Context,
) : MountDaemonResolver {
    override fun resolve(): File? {
        val abi = context.applicationInfo.nativeLibraryDir?.substringAfterLast('/') ?: return null
        val assetPath = "mountd/$abi/hcvault-mountd"
        val dest = File(context.noBackupFilesDir, "hcvault-mountd")
        if (dest.exists() && dest.canExecute()) {
            return dest
        }
        return try {
            context.assets.open(assetPath).use { input ->
                dest.outputStream().use { output -> input.copyTo(output) }
            }
            dest.setExecutable(true, false)
            dest
        } catch (_: Exception) {
            null
        }
    }
}