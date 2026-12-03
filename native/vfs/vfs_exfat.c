#include "vfs_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t u32le(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static vfs_status exfat_read_sectors(vfs_ctx* ctx, uint32_t lba, void* buf, uint32_t count) {
    uint64_t off = (uint64_t)lba * ctx->exfat_bytes_per_sector;
    return vfs_ctx_read(ctx, off, buf, (size_t)count * ctx->exfat_bytes_per_sector);
}

static vfs_status exfat_read_cluster(vfs_ctx* ctx, const uint32_t* fat, uint32_t cluster, uint8_t** out, size_t* out_len) {
    uint32_t spc = ctx->exfat_sectors_per_cluster;
    uint32_t bps = ctx->exfat_bytes_per_sector;
    size_t bytes = (size_t)spc * bps;
    uint8_t* data = malloc(bytes);
    if (data == NULL) {
        return VFS_ERR_INTERNAL;
    }
    uint32_t lba = ctx->exfat_cluster_heap + (cluster - 2u) * spc;
    vfs_status st = exfat_read_sectors(ctx, lba, data, spc);
    if (st != VFS_OK) {
        free(data);
        return st;
    }
    *out = data;
    *out_len = bytes;
    return VFS_OK;
}

static uint32_t exfat_next_cluster(const uint32_t* fat, uint32_t cluster) {
    return fat[cluster];
}

vfs_status vfs_exfat_open(vc_volume* vol, const uint8_t* boot, vfs_ctx** out) {
    if (vol == NULL || boot == NULL || out == NULL) {
        return VFS_ERR_INTERNAL;
    }
    vfs_ctx* ctx = calloc(1, sizeof(*ctx));
    if (ctx == NULL) {
        return VFS_ERR_INTERNAL;
    }
    ctx->vol = vol;
    ctx->fs_type = VFS_FS_EXFAT;
    ctx->exfat_fat_offset = u32le(boot + 80);
    ctx->exfat_fat_length = u32le(boot + 84);
    ctx->exfat_cluster_heap = u32le(boot + 88);
    ctx->exfat_root_cluster = u32le(boot + 92);
    ctx->exfat_bytes_per_sector = 1u << boot[104];
    ctx->exfat_sectors_per_cluster = 1u << boot[105];
    if (ctx->exfat_bytes_per_sector < 512 || ctx->exfat_root_cluster < 2) {
        free(ctx);
        return VFS_ERR_UNSUPPORTED;
    }
    *out = ctx;
    return VFS_OK;
}

static vfs_status load_fat(vfs_ctx* ctx, uint32_t** fat_out, size_t* entries_out) {
    uint32_t* fat = calloc(ctx->exfat_fat_length, sizeof(uint32_t));
    if (fat == NULL) {
        return VFS_ERR_INTERNAL;
    }
    vfs_status st = exfat_read_sectors(ctx, ctx->exfat_fat_offset, fat, ctx->exfat_fat_length);
    if (st != VFS_OK) {
        free(fat);
        return st;
    }
    size_t count = (size_t)ctx->exfat_fat_length * ctx->exfat_bytes_per_sector / 4u;
    *fat_out = fat;
    *entries_out = count;
    return VFS_OK;
}

typedef struct {
    char name[VFS_NAME_MAX];
    uint64_t size;
    uint32_t first_cluster;
    int is_dir;
    int valid;
} exfat_item;

static int exfat_cluster_chain(const uint32_t* fat, size_t fat_entries, uint32_t cluster, uint32_t* out, size_t cap, size_t* out_len) {
    size_t n = 0;
    while (cluster >= 2 && cluster < fat_entries && n < cap) {
        out[n++] = cluster;
        uint32_t next = fat[cluster];
        if (next >= 0xFFFFFFF8u) {
            break;
        }
        if (next == cluster) {
            return -1;
        }
        cluster = next;
    }
    if (out_len) {
        *out_len = n;
    }
    return 0;
}

static vfs_status exfat_read_stream(
    vfs_ctx* ctx,
    const uint32_t* fat,
    size_t fat_entries,
    uint32_t first_cluster,
    uint64_t size,
    void* buf,
    size_t cap,
    size_t* out_len) {
    uint32_t chain[4096];
    size_t chain_len = 0;
    if (exfat_cluster_chain(fat, fat_entries, first_cluster, chain, 4096, &chain_len) != 0) {
        return VFS_ERR_INTERNAL;
    }
    size_t total = 0;
    size_t want = size;
    if (want > cap) {
        want = cap;
    }
    for (size_t i = 0; i < chain_len && total < want; i++) {
        uint8_t* cluster = NULL;
        size_t cluster_len = 0;
        vfs_status st = exfat_read_cluster(ctx, fat, chain[i], &cluster, &cluster_len);
        if (st != VFS_OK) {
            return st;
        }
        size_t take = cluster_len;
        if (total + take > want) {
            take = want - total;
        }
        memcpy((uint8_t*)buf + total, cluster, take);
        total += take;
        free(cluster);
    }
    if (out_len) {
        *out_len = total;
    }
    return VFS_OK;
}

vfs_status vfs_exfat_list_dir(vfs_ctx* ctx, const char* path, vfs_dirent* entries, size_t cap, size_t* count) {
    if (ctx == NULL || entries == NULL || cap == 0) {
        return VFS_ERR_INTERNAL;
    }
    while (path != NULL && *path == '/') {
        path++;
    }
    if (path != NULL && *path != '\0') {
        return VFS_ERR_NOT_FOUND;
    }
    uint32_t* fat = NULL;
    size_t fat_entries = 0;
    vfs_status st = load_fat(ctx, &fat, &fat_entries);
    if (st != VFS_OK) {
        return st;
    }
    uint8_t* dir = NULL;
    size_t dir_len = 0;
    st = exfat_read_cluster(ctx, fat, ctx->exfat_root_cluster, &dir, &dir_len);
    if (st != VFS_OK) {
        free(fat);
        return st;
    }
    exfat_item items[128];
    int item_count = 0;
    memset(items, 0, sizeof(items));
    char name_acc[256];
    int name_len = 0;
    int secondary_count = 0;
    uint64_t stream_size = 0;
    uint32_t first_cluster = 0;
    int is_dir = 0;
    for (size_t off = 0; off + 32 <= dir_len; off += 32) {
        uint8_t* ent = dir + off;
        uint8_t type = ent[0];
        if (type == 0) {
            break;
        }
        if (type == 0x83) {
            int chars = ent[1];
            if (chars <= 0 || chars > 15) {
                continue;
            }
            name_len = chars;
            memset(name_acc, 0, sizeof(name_acc));
            for (int c = 0; c < chars; c++) {
                uint16_t ch = ent[2 + c * 2] | (ent[3 + c * 2] << 8);
                if (ch >= 0x20 && ch < 0x7F) {
                    name_acc[c] = (char)ch;
                }
            }
            secondary_count = 0;
        } else if (type == 0xC0 && name_len > 0) {
            secondary_count++;
            stream_size = u32le(ent + 8) | ((uint64_t)u32le(ent + 12) << 32);
            first_cluster = u32le(ent + 20);
            is_dir = (ent[3] & 0x10) != 0;
            if (secondary_count == 1) {
                if (item_count < 128) {
                    strncpy(items[item_count].name, name_acc, sizeof(items[item_count].name) - 1u);
                    items[item_count].name[sizeof(items[item_count].name) - 1u] = '\0';
                    items[item_count].size = stream_size;
                    items[item_count].first_cluster = first_cluster;
                    items[item_count].is_dir = is_dir;
                    items[item_count].valid = 1;
                    item_count++;
                }
            }
        }
    }
    free(dir);
    free(fat);
    size_t n = 0;
    for (int i = 0; i < item_count && n < cap; i++) {
        if (!items[i].valid) {
            continue;
        }
        snprintf(entries[n].name, sizeof(entries[n].name), "%s", items[i].name);
        entries[n].is_dir = items[i].is_dir;
        entries[n].size = items[i].size;
        n++;
    }
    if (count) {
        *count = n;
    }
    return VFS_OK;
}

static const char* exfat_basename(const char* path) {
    if (path == NULL) {
        return "";
    }
    while (*path == '/') {
        path++;
    }
    const char* slash = strrchr(path, '/');
    return slash != NULL ? slash + 1 : path;
}

vfs_status vfs_exfat_read_file(vfs_ctx* ctx, const char* path, void* buf, size_t cap, size_t* out_len) {
    if (path == NULL || buf == NULL) {
        return VFS_ERR_INTERNAL;
    }
    const char* base = exfat_basename(path);
    if (*base == '\0') {
        return VFS_ERR_NOT_FOUND;
    }
    uint32_t* fat = NULL;
    size_t fat_entries = 0;
    vfs_status st = load_fat(ctx, &fat, &fat_entries);
    if (st != VFS_OK) {
        return st;
    }
    uint8_t* dir = NULL;
    size_t dir_len = 0;
    st = exfat_read_cluster(ctx, fat, ctx->exfat_root_cluster, &dir, &dir_len);
    if (st != VFS_OK) {
        free(fat);
        return st;
    }
    exfat_item items[128];
    int item_count = 0;
    memset(items, 0, sizeof(items));
    char name_acc[256];
    int name_len = 0;
    int secondary_count = 0;
    for (size_t off = 0; off + 32 <= dir_len; off += 32) {
        uint8_t* ent = dir + off;
        uint8_t type = ent[0];
        if (type == 0) {
            break;
        }
        if (type == 0x83) {
            int chars = ent[1];
            name_len = chars;
            memset(name_acc, 0, sizeof(name_acc));
            for (int c = 0; c < chars && c < 15; c++) {
                uint16_t ch = ent[2 + c * 2] | (ent[3 + c * 2] << 8);
                if (ch >= 0x20 && ch < 0x7F) {
                    name_acc[c] = (char)ch;
                }
            }
            secondary_count = 0;
        } else if (type == 0xC0 && name_len > 0) {
            secondary_count++;
            if (secondary_count == 1 && item_count < 128) {
                strncpy(items[item_count].name, name_acc, sizeof(items[item_count].name) - 1u);
                items[item_count].name[sizeof(items[item_count].name) - 1u] = '\0';
                items[item_count].size = u32le(ent + 8) | ((uint64_t)u32le(ent + 12) << 32);
                items[item_count].first_cluster = u32le(ent + 20);
                items[item_count].is_dir = (ent[3] & 0x10) != 0;
                items[item_count].valid = 1;
                item_count++;
            }
        }
    }
    free(dir);
    const exfat_item* match = NULL;
    for (int i = 0; i < item_count; i++) {
        if (items[i].valid && strcasecmp(items[i].name, base) == 0 && !items[i].is_dir) {
            match = &items[i];
            break;
        }
    }
    if (match == NULL) {
        free(fat);
        return VFS_ERR_NOT_FOUND;
    }
    st = exfat_read_stream(ctx, fat, fat_entries, match->first_cluster, match->size, buf, cap, out_len);
    free(fat);
    return st;
}