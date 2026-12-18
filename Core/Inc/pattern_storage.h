#ifndef PATTERN_STORAGE_H
#define PATTERN_STORAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "pattern_logic.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PATTERN_FLASH_BASE       0x081E0000UL
#define PATTERN_FLASH_SIZE       (128UL * 1024UL)
#define PATTERN_FLASH_SLOT_SIZE  32UL
#define PATTERN_FLASH_SLOT_COUNT (PATTERN_FLASH_SIZE / PATTERN_FLASH_SLOT_SIZE)
#define PATTERN_MAGIC            0x50415454UL /* "PATT" */
#define PATTERN_VERSION          1U

typedef struct __attribute__((aligned(4))) {
    uint32_t magic;     /* 0x50415454 - programmed last for atomic commit */
    uint16_t version;   /* 1 */
    uint8_t  length;    /* 4..9 */
    uint8_t  reserved;  /* 0xFF */
    uint8_t  dots[9];   /* 0..8 */
    uint8_t  pad[3];    /* 0xFF */
    uint32_t sequence;  /* monotonically increasing */
    uint32_t reserved2; /* 0xFFFFFFFF */
    uint32_t crc32;     /* IEEE 802.3 software CRC32 over first 28 bytes */
} PatternFlashRecord_t;

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Static_assert(sizeof(PatternFlashRecord_t) == 32U, "PatternFlashRecord_t must be 32 bytes");
#endif

/* Pure C helpers (unit-testable on host) */
uint32_t PatternStorage_CalcCrc32(const uint8_t *data, size_t len);
bool     PatternStorage_IsSlotErased(const PatternFlashRecord_t *slot);
bool     PatternStorage_ValidateRecord(const PatternFlashRecord_t *rec);
void     PatternStorage_PackRecord(PatternFlashRecord_t *out, const Pattern_t *pattern, uint32_t sequence);
bool     PatternStorage_LoadFromBuffer(const PatternFlashRecord_t *slots, size_t slot_count,
                                       Pattern_t *out, uint32_t *out_seq);
size_t   PatternStorage_FindNextSlot(const PatternFlashRecord_t *slots, size_t slot_count);

/* Hardware Flash Sector 23 API */
bool PatternStorage_Load(Pattern_t *out);
bool PatternStorage_Save(const Pattern_t *in);

#ifdef __cplusplus
}
#endif

#endif /* PATTERN_STORAGE_H */
