#include "classfile.h"
#include "reader.h"

int classfile_parse_header(const uint8_t *data, size_t len, ClassFileHeader *out) {
    Reader r = { data, len, 0 };

    out->magic = read_u4(&r);
    if (out->magic != CLASSFILE_MAGIC) {
        return -1;  // 0xCAFEBABE가 아니면 .class가 아니다
    }
    out->minor_version       = read_u2(&r);
    out->major_version       = read_u2(&r);
    out->constant_pool_count = read_u2(&r);
    return 0;
}
