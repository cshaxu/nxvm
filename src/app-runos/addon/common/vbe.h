#ifndef RUNVID_VBE_H
#define RUNVID_VBE_H

#include <stdint.h>

typedef struct runvid_mode {
    uint16_t number, width, height, pitch;
    uint32_t base;
} runvid_mode;

uint16_t runvid_word(const uint8_t *bytes);
uint32_t runvid_dword(const uint8_t *bytes);
int runvid_describe(runvid_mode *mode, uint16_t number, const uint8_t *info,
    uint16_t version, uint32_t capacity);

#endif
