package org.hcvault.core.mount

import java.io.File

fun interface MountDaemonResolver {
    fun resolve(): File?
}