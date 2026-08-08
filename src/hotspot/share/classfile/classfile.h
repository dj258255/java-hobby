#ifndef HOTSPOT_CLASSFILE_CLASSFILE_H
#define HOTSPOT_CLASSFILE_CLASSFILE_H

#include <stdint.h>
#include <stddef.h>

#define CLASSFILE_MAGIC 0xCAFEBABEu

// .class 파일 맨 앞의 헤더. (Phase 1에서 constant pool 이하로 확장)
typedef struct {
    uint32_t magic;
    uint16_t minor_version;
    uint16_t major_version;
    uint16_t constant_pool_count;
} ClassFileHeader;

// 성공 0, 매직 불일치 등 실패 시 음수.
int classfile_parse_header(const uint8_t *data, size_t len, ClassFileHeader *out);

#endif
