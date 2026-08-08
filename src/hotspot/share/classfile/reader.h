#ifndef HOTSPOT_CLASSFILE_READER_H
#define HOTSPOT_CLASSFILE_READER_H

#include <stdint.h>
#include <stddef.h>

// .class 바이트열을 앞에서부터 순서대로 읽어나가는 커서.
typedef struct {
    const uint8_t *data;  // 파일 전체 바이트
    size_t len;           // 전체 길이
    size_t pos;           // 현재 읽는 위치
} Reader;

// .class의 모든 정수는 빅엔디언(big-endian, 상위 바이트 먼저)으로 저장된다.
uint8_t  read_u1(Reader *r);  // 1바이트
uint16_t read_u2(Reader *r);  // 2바이트 (빅엔디언)
uint32_t read_u4(Reader *r);  // 4바이트 (빅엔디언)

#endif
