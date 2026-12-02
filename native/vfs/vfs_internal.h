#pragma once

#include <stdint.h>

#include "hcvault/volume.h"
#include "hcvault/vfs.h"

enum { VFS_FS_FAT = 1, VFS_FS_EXFAT = 2 };

struct vfs_ctx {
    vc_volume* vol;
    int fs_type;
    int fat_bits;
    uint16_t bytes_per_sector;
    uint8_t sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t num_fats;
    uint16_t root_entry_count;
    uint16_t sectors_per_fat16;
    uint32_t sectors_per_fat32;
    uint32_t total_sectors;
    uint32_t root_cluster;
    uint32_t fat_start_sector;
    uint32_t data_start_sector;
    uint32_t cluster_count;
    /* exFAT (when fs_type == VFS_FS_EXFAT) */
    uint32_t exfat_bytes_per_sector;
    uint32_t exfat_sectors_per_cluster;
    uint32_t exfat_fat_offset;
    uint32_t exfat_fat_length;
    uint32_t exfat_cluster_heap;
    uint32_t exfat_root_cluster;
};

vfs_status vfs_exfat_open(vc_volume* vol, const uint8_t* boot, vfs_ctx** out);
vfs_status vfs_exfat_list_dir(vfs_ctx* ctx, const char* path, vfs_dirent* entries, size_t cap, size_t* count);
vfs_status vfs_exfat_read_file(vfs_ctx* ctx, const char* path, void* buf, size_t cap, size_t* out_len);

vfs_status vfs_ctx_read(vfs_ctx* ctx, uint64_t offset, void* buf, size_t len);
vfs_status vfs_ctx_write(vfs_ctx* ctx, uint64_t offset, const void* buf, size_t len);
vfs_status vfs_ctx_read_sector(vfs_ctx* ctx, uint32_t lba, void* buf);
vfs_status vfs_ctx_write_sector(vfs_ctx* ctx, uint32_t lba, const void* buf);