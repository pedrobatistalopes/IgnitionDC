#ifndef IGN_DC_SAVE_CODEC_H
#define IGN_DC_SAVE_CODEC_H
#include <stddef.h>
#include <stdint.h>
/* PackBits-style runs/literals, independently validated before loading. */
size_t dc_save_pack(const uint8_t *src, size_t len, uint8_t *dst, size_t capacity);
int dc_save_unpack(const uint8_t *src, size_t len, uint8_t *dst, size_t expected);
uint32_t dc_save_checksum(const uint8_t *src, size_t len);
#endif
