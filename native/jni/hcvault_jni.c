#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "hcvault/volume.h"
#include "hcvault/vfs.h"

static vc_volume* ptr(jlong handle) {
    return (vc_volume*)(intptr_t)handle;
}

enum { FS_KIND_UNKNOWN = 0, FS_KIND_FAT = 1, FS_KIND_EXFAT = 2, FS_KIND_NTFS = 3 };

static int probe_fs_kind(const uint8_t* boot, size_t len) {
    if (len < 512) {
        return FS_KIND_UNKNOWN;
    }
    if (boot[510] == 0x55 && boot[511] == 0xAA) {
        if (memcmp(boot + 3, "EXFAT   ", 8) == 0) {
            return FS_KIND_EXFAT;
        }
        if (memcmp(boot + 3, "NTFS    ", 8) == 0) {
            return FS_KIND_NTFS;
        }
        return FS_KIND_FAT;
    }
    if (memcmp(boot + 3, "EXFAT   ", 8) == 0) {
        return FS_KIND_EXFAT;
    }
    if (memcmp(boot + 3, "NTFS    ", 8) == 0) {
        return FS_KIND_NTFS;
    }
    return FS_KIND_UNKNOWN;
}

static void release_keyfile_buffers(JNIEnv* env, jobjectArray keyfiles_arr, jbyte** ptrs, jsize count) {
    if (keyfiles_arr == NULL || ptrs == NULL) {
        return;
    }
    for (jsize i = 0; i < count; i++) {
        if (ptrs[i] != NULL) {
            jobject elem = (*env)->GetObjectArrayElement(env, keyfiles_arr, i);
            if (elem != NULL) {
                (*env)->ReleaseByteArrayElements(env, (jbyteArray)elem, ptrs[i], JNI_ABORT);
                (*env)->DeleteLocalRef(env, elem);
            }
        }
    }
    free(ptrs);
}

JNIEXPORT jlong JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeOpen(
    JNIEnv* env,
    jclass /*clazz*/,
    jint fd,
    jbyteArray password_utf8,
    jint pim,
    jobjectArray keyfiles_arr,
    jint header_mode,
    jboolean try_backup) {
    if (password_utf8 == NULL) {
        return -(jlong)VC_ERR_AUTH;
    }
    jsize pw_len = (*env)->GetArrayLength(env, password_utf8);
    jbyte* pw_bytes = (*env)->GetByteArrayElements(env, password_utf8, NULL);
    if (pw_bytes == NULL) {
        return -(jlong)VC_ERR_INTERNAL;
    }

    jsize kf_count = keyfiles_arr != NULL ? (*env)->GetArrayLength(env, keyfiles_arr) : 0;
    const uint8_t** key_ptrs = NULL;
    size_t* key_lens = NULL;
    jbyte** kf_bufs = NULL;

    if (kf_count > 0) {
        key_ptrs = calloc((size_t)kf_count, sizeof(*key_ptrs));
        key_lens = calloc((size_t)kf_count, sizeof(*key_lens));
        kf_bufs = calloc((size_t)kf_count, sizeof(*kf_bufs));
        if (key_ptrs == NULL || key_lens == NULL || kf_bufs == NULL) {
            (*env)->ReleaseByteArrayElements(env, password_utf8, pw_bytes, JNI_ABORT);
            free(key_ptrs);
            free(key_lens);
            free(kf_bufs);
            return -(jlong)VC_ERR_INTERNAL;
        }
        for (jsize i = 0; i < kf_count; i++) {
            jobject elem = (*env)->GetObjectArrayElement(env, keyfiles_arr, i);
            if (elem == NULL) {
                release_keyfile_buffers(env, keyfiles_arr, kf_bufs, kf_count);
                free(key_ptrs);
                free(key_lens);
                (*env)->ReleaseByteArrayElements(env, password_utf8, pw_bytes, JNI_ABORT);
                return -(jlong)VC_ERR_KEYFILE;
            }
            jbyteArray arr = (jbyteArray)elem;
            kf_bufs[i] = (*env)->GetByteArrayElements(env, arr, NULL);
            if (kf_bufs[i] == NULL) {
                (*env)->DeleteLocalRef(env, elem);
                release_keyfile_buffers(env, keyfiles_arr, kf_bufs, kf_count);
                free(key_ptrs);
                free(key_lens);
                (*env)->ReleaseByteArrayElements(env, password_utf8, pw_bytes, JNI_ABORT);
                return -(jlong)VC_ERR_INTERNAL;
            }
            key_lens[i] = (size_t)(*env)->GetArrayLength(env, arr);
            key_ptrs[i] = (const uint8_t*)kf_bufs[i];
            (*env)->DeleteLocalRef(env, elem);
        }
    }

    vc_open_params params = {
        .password = (const char*)pw_bytes,
        .password_len = (size_t)pw_len,
        .pim = pim,
        .keyfiles = key_ptrs,
        .keyfile_lens = key_lens,
        .keyfile_count = (size_t)kf_count,
        .hidden = header_mode,
        .abort_flag = NULL,
        .prf = VC_PRF_AUTO,
        .flags = try_backup ? (unsigned)VC_OPEN_TRY_BACKUP : 0u,
        .protect_hidden = NULL,
    };

    vc_volume* vol = NULL;
    vc_status st = vc_open(fd, &params, &vol);
    (*env)->ReleaseByteArrayElements(env, password_utf8, pw_bytes, JNI_ABORT);
    release_keyfile_buffers(env, keyfiles_arr, kf_bufs, kf_count);
    free(key_ptrs);
    free(key_lens);
    free(kf_bufs);

    if (st != VC_OK) {
        return -(jlong)st;
    }
    return (jlong)(intptr_t)vol;
}

JNIEXPORT void JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeClose(JNIEnv* env, jclass /*clazz*/, jlong handle) {
    (void)env;
    if (handle <= 0) {
        return;
    }
    vc_close(ptr(handle));
}

JNIEXPORT jlong JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeDataSize(JNIEnv* env, jclass /*clazz*/, jlong handle) {
    (void)env;
    if (handle <= 0) {
        return 0;
    }
    return (jlong)vc_data_size(ptr(handle));
}

JNIEXPORT jobject JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeGetInfo(JNIEnv* env, jclass /*clazz*/, jlong handle) {
    if (handle <= 0) {
        return NULL;
    }
    vc_info info;
    if (vc_get_info(ptr(handle), &info) != VC_OK) {
        return NULL;
    }
    uint8_t boot[512];
  int fs_kind = FS_KIND_UNKNOWN;
    if (vc_read(ptr(handle), 0, boot, sizeof(boot)) == VC_OK) {
        fs_kind = probe_fs_kind(boot, sizeof(boot));
    }

    jclass cls = (*env)->FindClass(env, "org/hcvault/core/crypto/VolumeInfo");
    if (cls == NULL) {
        return NULL;
    }
    jclass fs_cls = (*env)->FindClass(env, "org/hcvault/core/crypto/VolumeFilesystemKind");
    if (fs_cls == NULL) {
        return NULL;
    }
    jmethodID fs_valueof = (*env)->GetStaticMethodID(env, fs_cls, "values", "()[Lorg/hcvault/core/crypto/VolumeFilesystemKind;");
    if (fs_valueof == NULL) {
        return NULL;
    }
    jobjectArray fs_values = (jobjectArray)(*env)->CallStaticObjectMethod(env, fs_cls, fs_valueof);
    if (fs_values == NULL) {
        return NULL;
    }
    int fs_index = fs_kind;
    if (fs_index < 0 || fs_index > 3) {
        fs_index = 0;
    }
    jobject fs_kind_obj = (*env)->GetObjectArrayElement(env, fs_values, (jsize)fs_index);

    jmethodID ctor = (*env)->GetMethodID(
        env, cls, "<init>",
        "(Ljava/lang/String;Ljava/lang/String;ZZLorg/hcvault/core/crypto/VolumeFilesystemKind;)V");
    if (ctor == NULL) {
        return NULL;
    }
    jstring cipher = (*env)->NewStringUTF(env, info.cipher_name);
    jstring prf = (*env)->NewStringUTF(env, info.prf_name);
    return (*env)->NewObject(
        env, cls, ctor, cipher, prf, info.hidden ? JNI_TRUE : JNI_FALSE, info.readonly ? JNI_TRUE : JNI_FALSE, fs_kind_obj);
}

JNIEXPORT jint JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeRead(
    JNIEnv* env,
    jclass /*clazz*/,
    jlong handle,
    jlong offset,
    jbyteArray out,
    jint len) {
    if (handle <= 0 || out == NULL || len <= 0) {
        return (jint)VC_ERR_IO;
    }
    jbyte* buf = (*env)->GetByteArrayElements(env, out, NULL);
    if (buf == NULL) {
        return (jint)VC_ERR_INTERNAL;
    }
    vc_status st = vc_read(ptr(handle), (uint64_t)offset, buf, (size_t)len);
    (*env)->ReleaseByteArrayElements(env, out, buf, 0);
    return (jint)st;
}

static jobjectArray make_vfs_entry_array(JNIEnv* env, const vfs_dirent* entries, size_t count) {
    jclass entry_cls = (*env)->FindClass(env, "org/hcvault/core/crypto/VfsEntry");
    if (entry_cls == NULL) {
        return NULL;
    }
    jmethodID ctor = (*env)->GetMethodID(env, entry_cls, "<init>", "(Ljava/lang/String;ZJ)V");
    if (ctor == NULL) {
        return NULL;
    }
    jobjectArray arr = (*env)->NewObjectArray(env, (jsize)count, entry_cls, NULL);
    if (arr == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < count; i++) {
        jstring name = (*env)->NewStringUTF(env, entries[i].name);
        if (name == NULL) {
            return NULL;
        }
        jobject entry = (*env)->NewObject(
            env, entry_cls, ctor, name, entries[i].is_dir ? JNI_TRUE : JNI_FALSE, (jlong)entries[i].size);
        (*env)->DeleteLocalRef(env, name);
        if (entry == NULL) {
            return NULL;
        }
        (*env)->SetObjectArrayElement(env, arr, (jsize)i, entry);
        (*env)->DeleteLocalRef(env, entry);
    }
    return arr;
}

JNIEXPORT jobjectArray JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeListDir(
    JNIEnv* env,
    jclass /*clazz*/,
    jlong handle,
    jstring path) {
    if (handle <= 0) {
        return NULL;
    }
    const char* path_utf = path != NULL ? (*env)->GetStringUTFChars(env, path, NULL) : "/";
    vfs_ctx* vfs = NULL;
    vfs_status vst = vfs_open(ptr(handle), &vfs);
    if (vst != VFS_OK) {
        if (path != NULL && path_utf != NULL) {
            (*env)->ReleaseStringUTFChars(env, path, path_utf);
        }
        return NULL;
    }
    vfs_dirent entries[512];
    size_t count = 0;
    vst = vfs_list_dir(vfs, path_utf != NULL ? path_utf : "/", entries, 512, &count);
    vfs_close(vfs);
    if (path != NULL && path_utf != NULL) {
        (*env)->ReleaseStringUTFChars(env, path, path_utf);
    }
    if (vst != VFS_OK) {
        return NULL;
    }
    return make_vfs_entry_array(env, entries, count);
}

JNIEXPORT jbyteArray JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeReadFile(
    JNIEnv* env,
    jclass /*clazz*/,
    jlong handle,
    jstring path,
    jlong max_len) {
    if (handle <= 0 || path == NULL) {
        return NULL;
    }
    const char* path_utf = (*env)->GetStringUTFChars(env, path, NULL);
    if (path_utf == NULL) {
        return NULL;
    }
    vfs_ctx* vfs = NULL;
    if (vfs_open(ptr(handle), &vfs) != VFS_OK) {
        (*env)->ReleaseStringUTFChars(env, path, path_utf);
        return NULL;
    }
    size_t cap = max_len > 0 && max_len < (jlong)(SIZE_MAX / 2) ? (size_t)max_len : (size_t)(2 * 1024 * 1024);
    void* buf = malloc(cap);
    if (buf == NULL) {
        vfs_close(vfs);
        (*env)->ReleaseStringUTFChars(env, path, path_utf);
        return NULL;
    }
    size_t out_len = 0;
    vfs_status st = vfs_read_file(vfs, path_utf, buf, cap, &out_len);
    vfs_close(vfs);
    (*env)->ReleaseStringUTFChars(env, path, path_utf);
    if (st != VFS_OK) {
        free(buf);
        return NULL;
    }
    jbyteArray arr = (*env)->NewByteArray(env, (jsize)out_len);
    if (arr == NULL) {
        free(buf);
        return NULL;
    }
    (*env)->SetByteArrayRegion(env, arr, 0, (jsize)out_len, (const jbyte*)buf);
    free(buf);
    return arr;
}

JNIEXPORT jint JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeCreateFile(
    JNIEnv* env,
    jclass /*clazz*/,
    jstring path,
    jbyteArray password_utf8,
    jint pim,
    jlong volume_size,
    jint prf,
    jlong hidden_size) {
    if (path == NULL || password_utf8 == NULL) {
        return (jint)VC_ERR_IO;
    }
    const char* path_utf = (*env)->GetStringUTFChars(env, path, NULL);
    if (path_utf == NULL) {
        return (jint)VC_ERR_INTERNAL;
    }
    jsize pw_len = (*env)->GetArrayLength(env, password_utf8);
    jbyte* pw_bytes = (*env)->GetByteArrayElements(env, password_utf8, NULL);
    if (pw_bytes == NULL) {
        (*env)->ReleaseStringUTFChars(env, path, path_utf);
        return (jint)VC_ERR_INTERNAL;
    }
    vc_create_params params = {
        .password = (const char*)pw_bytes,
        .password_len = (size_t)pw_len,
        .pim = pim,
        .keyfiles = NULL,
        .keyfile_lens = NULL,
        .keyfile_count = 0,
        .prf = prf != 0 ? prf : VC_PRF_SHA512,
        .ea = 0,
        .hidden = hidden_size > 0 ? VC_HEADER_HIDDEN : VC_HEADER_NORMAL,
        .volume_size = (uint64_t)volume_size,
        .hidden_size = (uint64_t)hidden_size,
    };
    vc_status st = vc_create_file(path_utf, &params);
    (*env)->ReleaseByteArrayElements(env, password_utf8, pw_bytes, JNI_ABORT);
    (*env)->ReleaseStringUTFChars(env, path, path_utf);
    return (jint)st;
}

JNIEXPORT jint JNICALL
Java_org_hcvault_core_crypto_internal_NativeVolume_nativeFormatFat12(JNIEnv* env, jclass /*clazz*/, jlong handle) {
    (void)env;
    if (handle <= 0) {
        return (jint)VC_ERR_IO;
    }
    return (jint)vc_format_fat12(ptr(handle));
}