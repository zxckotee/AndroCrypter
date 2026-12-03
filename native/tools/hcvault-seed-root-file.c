#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "Tcdefs.h"
#include "hcvault/vfs.h"
#include "hcvault/volume.h"

static char* slurp(const char* path, size_t* len) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return NULL;
    }
    FILE* f = fdopen(fd, "rb");
    if (f == NULL) {
        close(fd);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    char* buf = malloc((size_t)n);
    if (buf == NULL) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    if (len) {
        *len = buf ? (size_t)n : 0;
    }
    return buf;
}

int main(int argc, char** argv) {
    const char* volume = NULL;
    const char* pwfile = NULL;
    const char* basename = "README.TXT";
    const char* textfile = NULL;
    const char* inline_data = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--volume") == 0 && i + 1 < argc) {
            volume = argv[++i];
        } else if (strcmp(argv[i], "--password-file") == 0 && i + 1 < argc) {
            pwfile = argv[++i];
        } else if (strcmp(argv[i], "--basename") == 0 && i + 1 < argc) {
            basename = argv[++i];
        } else if (strcmp(argv[i], "--file") == 0 && i + 1 < argc) {
            textfile = argv[++i];
        } else if (strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
            inline_data = argv[++i];
        }
    }
    if (volume == NULL || pwfile == NULL) {
        fprintf(
            stderr,
            "Usage: %s --volume PATH --password-file PATH [--basename NAME] (--file PATH | --data TEXT)\n",
            argv[0]);
        return 2;
    }

    size_t pwlen;
    char* pw = slurp(pwfile, &pwlen);
    if (pw == NULL) {
        return 1;
    }

    const char* payload = inline_data;
    size_t paylen = 0;
    char* owned = NULL;
    if (textfile != NULL) {
        owned = slurp(textfile, &paylen);
        payload = owned;
    } else if (inline_data != NULL) {
        paylen = strlen(inline_data);
    } else {
        fprintf(stderr, "need --file or --data\n");
        burn(pw, pwlen);
        free(pw);
        return 2;
    }
    if (payload == NULL || paylen == 0) {
        fprintf(stderr, "empty payload\n");
        burn(pw, pwlen);
        free(pw);
        free(owned);
        return 1;
    }

    int fd = open(volume, O_RDWR);
    if (fd < 0) {
        perror(volume);
        burn(pw, pwlen);
        free(pw);
        free(owned);
        return 1;
    }

    vc_open_params params = {};
    params.password = pw;
    params.password_len = pwlen;
    vc_volume* vol = NULL;
    vc_status st = vc_open(fd, &params, &vol);
    burn(pw, pwlen);
    free(pw);
    if (st != VC_OK) {
        fprintf(stderr, "vc_open: %d\n", (int)st);
        close(fd);
        free(owned);
        return 1;
    }

    vfs_ctx* vfs = NULL;
    if (vfs_open(vol, &vfs) != VFS_OK) {
        vc_close(vol);
        close(fd);
        free(owned);
        return 1;
    }

    vfs_status vst = vfs_fat_put_root_file(vfs, basename, payload, paylen);
    vfs_close(vfs);
    if (vc_flush(vol) != VC_OK) {
        fprintf(stderr, "vc_flush failed\n");
    }
    vc_close(vol);
    close(fd);
    free(owned);

    if (vst != VFS_OK) {
        fprintf(stderr, "vfs_fat_put_root_file: %d\n", (int)vst);
        return 1;
    }
    return 0;
}