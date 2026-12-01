/*
 * release_manifest.c - dependency-free integrity manifest for Chicago-95 releases.
 *
 * It hashes every file with two independent, fast, non-cryptographic checks
 * (CRC-32/ISO-HDLC and FNV-1a 64-bit).  The strong cryptographic digests are
 * produced by release_archives.rs via sha256sum/b2sum/b3sum.
 *
 * Usage:
 *   release_manifest FILE...             emit path<TAB>size<TAB>crc32<TAB>fnv1a64
 *   release_manifest --verify MANIFEST   re-check every row of a manifest
 *
 * Build:
 *   cc -std=c11 -O2 -Wall -Wextra -o release_manifest release_manifest.c
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHUNK 65536u

static uint32_t crc_table[256];
static int crc_table_ready;

static void crc_table_init(void)
{
    uint32_t i, j, c;
    if (crc_table_ready) {
        return;
    }
    for (i = 0; i < 256; ++i) {
        c = i;
        for (j = 0; j < 8; ++j) {
            c = (c & 1u) ? (0xedb88320u ^ (c >> 1)) : (c >> 1);
        }
        crc_table[i] = c;
    }
    crc_table_ready = 1;
}

static uint32_t crc32_update(uint32_t crc, const unsigned char *buf, size_t len)
{
    size_t i;
    for (i = 0; i < len; ++i) {
        crc = crc_table[(crc ^ buf[i]) & 0xffu] ^ (crc >> 8);
    }
    return crc;
}

static uint64_t fnv1a_update(uint64_t hash, const unsigned char *buf, size_t len)
{
    size_t i;
    for (i = 0; i < len; ++i) {
        hash ^= (uint64_t)buf[i];
        hash *= 0x100000001b3ULL;
    }
    return hash;
}

struct file_hash {
    uint64_t size;
    uint32_t crc32;
    uint64_t fnv1a;
};

/* Returns 0 on success, -1 on I/O error (a message is printed to stderr). */
static int hash_file(const char *path, struct file_hash *out)
{
    unsigned char buf[CHUNK];
    FILE *fp;
    size_t n;

    fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "release_manifest: %s: %s\n", path, strerror(errno));
        return -1;
    }

    out->size = 0;
    out->crc32 = 0xffffffffu;
    out->fnv1a = 0xcbf29ce484222325ULL;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        out->size += (uint64_t)n;
        out->crc32 = crc32_update(out->crc32, buf, n);
        out->fnv1a = fnv1a_update(out->fnv1a, buf, n);
    }
    if (ferror(fp)) {
        fprintf(stderr, "release_manifest: %s: read error\n", path);
        fclose(fp);
        return -1;
    }
    fclose(fp);

    out->crc32 ^= 0xffffffffu;
    return 0;
}

static int emit(const char *path)
{
    struct file_hash h;
    if (hash_file(path, &h) != 0) {
        return -1;
    }
    printf("%s\t%llu\t%08x\t%016llx\n", path,
           (unsigned long long)h.size, h.crc32,
           (unsigned long long)h.fnv1a);
    return 0;
}

static int verify(const char *manifest)
{
    char line[8192];
    FILE *fp;
    int bad = 0;
    unsigned long lineno = 0;

    fp = fopen(manifest, "r");
    if (fp == NULL) {
        fprintf(stderr, "release_manifest: %s: %s\n", manifest, strerror(errno));
        return 2;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *path, *size_s, *crc_s, *fnv_s, *save = NULL, *nl;
        struct file_hash h;
        unsigned long long size;
        unsigned int crc;
        unsigned long long fnv;

        ++lineno;
        nl = strchr(line, '\n');
        if (nl != NULL) {
            *nl = '\0';
        }
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        path = strtok_r(line, "\t", &save);
        size_s = strtok_r(NULL, "\t", &save);
        crc_s = strtok_r(NULL, "\t", &save);
        fnv_s = strtok_r(NULL, "\t", &save);
        if (path == NULL || size_s == NULL || crc_s == NULL || fnv_s == NULL) {
            fprintf(stderr, "release_manifest: %s:%lu: malformed row\n",
                    manifest, lineno);
            bad = 1;
            continue;
        }

        size = strtoull(size_s, NULL, 10);
        crc = (unsigned int)strtoul(crc_s, NULL, 16);
        fnv = strtoull(fnv_s, NULL, 16);
        if (hash_file(path, &h) != 0) {
            bad = 1;
            continue;
        }
        if (h.size != size || h.crc32 != crc || h.fnv1a != fnv) {
            fprintf(stderr, "MISMATCH %s\n", path);
            bad = 1;
        } else {
            printf("OK %s\n", path);
        }
    }

    if (ferror(fp)) {
        fprintf(stderr, "release_manifest: %s: read error\n", manifest);
        bad = 1;
    }
    fclose(fp);
    return bad;
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "Usage:\n"
            "  %s FILE...                 emit TSV manifest rows\n"
            "  %s --verify MANIFEST      verify a previously emitted manifest\n",
            prog, prog);
}

int main(int argc, char **argv)
{
    int i;

    crc_table_init();
    if (argc < 2) {
        usage(argv[0]);
        return 2;
    }
    if (strcmp(argv[1], "--verify") == 0) {
        if (argc != 3) {
            usage(argv[0]);
            return 2;
        }
        return verify(argv[2]);
    }
    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
        usage(argv[0]);
        return 0;
    }

    for (i = 1; i < argc; ++i) {
        if (emit(argv[i]) != 0) {
            return 1;
        }
    }
    return 0;
}
