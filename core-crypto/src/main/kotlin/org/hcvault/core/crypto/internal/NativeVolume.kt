package org.hcvault.core.crypto.internal

import org.hcvault.core.crypto.VfsEntry
import org.hcvault.core.crypto.VolumeInfo

@Suppress("LongParameterList")
internal object NativeVolume {
    init {
        System.loadLibrary("hcvault_jni")
    }

    external fun nativeOpen(
        fd: Int,
        passwordUtf8: ByteArray,
        pim: Int,
        keyfiles: Array<ByteArray>?,
        headerMode: Int,
        tryBackup: Boolean,
    ): Long

    external fun nativeClose(handle: Long)

    external fun nativeDataSize(handle: Long): Long

    external fun nativeGetInfo(handle: Long): VolumeInfo?

    /** On success returns [vc_status] VC_OK (0); otherwise a positive error code. */
    external fun nativeRead(handle: Long, offset: Long, out: ByteArray, len: Int): Int

    external fun nativeListDir(handle: Long, path: String): Array<VfsEntry>?

    external fun nativeReadFile(handle: Long, path: String, maxLen: Long): ByteArray?

    external fun nativeCreateFile(
        path: String,
        passwordUtf8: ByteArray,
        pim: Int,
        volumeSize: Long,
        prf: Int,
        hiddenSize: Long,
    ): Int

    external fun nativeFormatFat12(handle: Long): Int
}