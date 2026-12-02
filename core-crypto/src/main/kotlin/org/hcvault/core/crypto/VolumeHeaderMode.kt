package org.hcvault.core.crypto

/** Maps to `VC_HEADER_*` in [`native/include/hcvault/volume.h`](../../native/include/hcvault/volume.h). */
enum class VolumeHeaderMode(val nativeValue: Int) {
    Auto(0),
    HiddenOnly(1),
    NormalOnly(2),
}