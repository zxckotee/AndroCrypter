package org.hcvault.app.ui

import android.content.Context
import org.hcvault.app.R
import org.hcvault.core.common.VaultError
import org.hcvault.core.crypto.VolumeFilesystemKind

fun VaultError.toUserMessage(context: Context): String = when (this) {
    VaultError.Auth -> context.getString(R.string.err_auth)
    VaultError.Cancelled -> context.getString(R.string.err_cancelled)
    VaultError.UnsupportedFormat -> context.getString(R.string.err_unsupported)
    VaultError.NotSeekable -> context.getString(R.string.err_io)
    is VaultError.Io -> {
        if (code == "keyfile" || detail == "keyfile") {
            context.getString(R.string.err_keyfile)
        } else {
            context.getString(R.string.err_io)
        }
    }
    is VaultError.Internal -> context.getString(R.string.err_internal)
}

fun VolumeFilesystemKind.mountRequiredMessage(context: Context): String? = when (this) {
    VolumeFilesystemKind.Ntfs -> context.getString(R.string.ntfs_mount_required)
    else -> null
}

fun String.toVaultError(): VaultError = when (this) {
    VaultError.Auth.code -> VaultError.Auth
    VaultError.Cancelled.code -> VaultError.Cancelled
    VaultError.UnsupportedFormat.code -> VaultError.UnsupportedFormat
    VaultError.NotSeekable.code -> VaultError.NotSeekable
  "keyfile", "ERR_KEYFILE" -> VaultError.Io("keyfile")
    VaultError.Io("").code -> VaultError.Io("native I/O")
    else -> if (startsWith("ERR_IO")) VaultError.Io("io") else VaultError.Internal(this)
}