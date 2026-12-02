# JNI bridge (hcvault_jni) — method names must survive R8 for native registration.
-keepclasseswithmembernames class org.hcvault.core.crypto.internal.NativeVolume {
    native <methods>;
}
-keep class org.hcvault.core.crypto.VolumeInfo { *; }
-keep class org.hcvault.core.crypto.VfsEntry { *; }
-keep enum org.hcvault.core.crypto.VolumeFilesystemKind { *; }
-keep enum org.hcvault.core.crypto.VolumeHeaderMode { *; }