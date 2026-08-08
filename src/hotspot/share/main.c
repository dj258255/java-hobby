#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "classfile/classfile.h"

// 파일 전체를 malloc 버퍼로 읽어온다. 성공 시 길이, 실패 시 -1.
static long read_file(const char *path, uint8_t **out) {
    FILE *f = fopen(path, "rb");
    if (!f) { return -1; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc((size_t)n);
    if (!buf) { fclose(f); return -1; }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return -1; }
    fclose(f);
    *out = buf;
    return n;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file.class>\n", argv[0]);
        return 1;
    }

    uint8_t *data;
    long len = read_file(argv[1], &data);
    if (len < 0) {
        fprintf(stderr, "파일을 읽을 수 없습니다: %s\n", argv[1]);
        return 1;
    }

    ClassFileHeader h;
    if (classfile_parse_header(data, (size_t)len, &h) != 0) {
        fprintf(stderr, ".class 파일이 아닙니다 (magic=0x%08X, 기대=0x%08X)\n",
                h.magic, CLASSFILE_MAGIC);
        free(data);
        return 1;
    }

    printf("magic               = 0x%08X\n", h.magic);
    printf("minor_version       = %u\n", h.minor_version);
    printf("major_version       = %u  (Java %d)\n", h.major_version, h.major_version - 44);
    printf("constant_pool_count = %u\n", h.constant_pool_count);

    free(data);
    return 0;
}
