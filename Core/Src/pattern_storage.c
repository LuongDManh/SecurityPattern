#include "pattern_storage.h"
#include <string.h>

#if !defined(HOST_TEST) && !defined(SIMULATOR)
#include "stm32f4xx_hal.h"
#endif

uint32_t PatternStorage_CalcCrc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFUL;
    for (size_t i = 0U; i < len; i++) {
        crc ^= (uint32_t)data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            uint32_t mask = (uint32_t)(-(int32_t)(crc & 1UL));
            crc = (crc >> 1U) ^ (0xEDB88320UL & mask);
        }
    }
    return ~crc;
}

bool PatternStorage_IsSlotErased(const PatternFlashRecord_t *slot)
{
    if (slot == NULL) {
        return false;
    }
    uint32_t words[8];
    memcpy(words, slot, sizeof(words));
    for (size_t i = 0U; i < 8U; i++) {
        if (words[i] != 0xFFFFFFFFUL) {
            return false;
        }
    }
    return true;
}

bool PatternStorage_ValidateRecord(const PatternFlashRecord_t *rec)
{
    if (rec == NULL) {
        return false;
    }
    if (rec->magic != PATTERN_MAGIC || rec->version != PATTERN_VERSION) {
        return false;
    }

    uint32_t expected_crc = PatternStorage_CalcCrc32(
        (const uint8_t *)rec, offsetof(PatternFlashRecord_t, crc32));
    if (rec->crc32 != expected_crc) {
        return false;
    }

    Pattern_t tmp;
    Pattern_Reset(&tmp);
    tmp.length = rec->length;
    if (tmp.length > PATTERN_MAX_LEN) {
        return false;
    }
    memcpy(tmp.dots, rec->dots, PATTERN_MAX_LEN);
    return Pattern_IsValid(&tmp);
}

void PatternStorage_PackRecord(PatternFlashRecord_t *out, const Pattern_t *pattern, uint32_t sequence)
{
    if (out == NULL || pattern == NULL) {
        return;
    }
    memset(out, 0xFF, sizeof(*out));
    out->magic = PATTERN_MAGIC;
    out->version = PATTERN_VERSION;
    out->length = pattern->length;
    out->reserved = 0xFFU;
    memcpy(out->dots, pattern->dots, PATTERN_MAX_LEN);
    out->sequence = sequence;
    out->reserved2 = 0xFFFFFFFFUL;
    out->crc32 = PatternStorage_CalcCrc32(
        (const uint8_t *)out, offsetof(PatternFlashRecord_t, crc32));
}

bool PatternStorage_LoadFromBuffer(const PatternFlashRecord_t *slots, size_t slot_count,
                                   Pattern_t *out, uint32_t *out_seq)
{
    if (slots == NULL || slot_count == 0U || out == NULL) {
        return false;
    }

    for (size_t i = slot_count; i > 0U; i--) {
        const PatternFlashRecord_t *rec = &slots[i - 1U];
        if (rec->magic == 0xFFFFFFFFUL) {
            continue;
        }
        if (PatternStorage_ValidateRecord(rec)) {
            Pattern_Reset(out);
            out->length = rec->length;
            memcpy(out->dots, rec->dots, rec->length);
            if (out_seq != NULL) {
                *out_seq = rec->sequence;
            }
            return true;
        }
    }
    return false;
}

size_t PatternStorage_FindNextSlot(const PatternFlashRecord_t *slots, size_t slot_count)
{
    if (slots == NULL || slot_count == 0U) {
        return 0U;
    }
    /* Scan backwards using full 32-byte all-erased check to skip torn-write slots */
    for (size_t i = slot_count; i > 0U; i--) {
        if (!PatternStorage_IsSlotErased(&slots[i - 1U])) {
            return i;
        }
    }
    return 0U;
}

#if !defined(HOST_TEST) && !defined(SIMULATOR)

bool PatternStorage_Load(Pattern_t *out)
{
    const PatternFlashRecord_t *slots = (const PatternFlashRecord_t *)PATTERN_FLASH_BASE;
    return PatternStorage_LoadFromBuffer(slots, PATTERN_FLASH_SLOT_COUNT, out, NULL);
}

bool PatternStorage_Save(const Pattern_t *in)
{
    if (in == NULL || !Pattern_IsValid(in)) {
        return false;
    }

    const PatternFlashRecord_t *slots = (const PatternFlashRecord_t *)PATTERN_FLASH_BASE;
    Pattern_t prev;
    uint32_t prev_seq = 0U;
    uint32_t next_seq = 1U;
    if (PatternStorage_LoadFromBuffer(slots, PATTERN_FLASH_SLOT_COUNT, &prev, &prev_seq)) {
        next_seq = prev_seq + 1U;
    }

    size_t next_slot = PatternStorage_FindNextSlot(slots, PATTERN_FLASH_SLOT_COUNT);

    PatternFlashRecord_t rec;
    PatternStorage_PackRecord(&rec, in, next_seq);

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return false;
    }

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

    bool ok = true;
    if (next_slot >= PATTERN_FLASH_SLOT_COUNT) {
        FLASH_EraseInitTypeDef erase = {0};
        uint32_t sector_error = 0U;
        erase.TypeErase = FLASH_TYPEERASE_SECTORS;
        erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
        erase.Sector = FLASH_SECTOR_23;
        erase.NbSectors = 1U;
        if (HAL_FLASHEx_Erase(&erase, &sector_error) != HAL_OK) {
            ok = false;
        } else {
            next_slot = 0U;
        }
    }

    if (ok) {
        uint32_t words[8];
        memcpy(words, &rec, sizeof(words));
        uint32_t base_addr = PATTERN_FLASH_BASE + (uint32_t)(next_slot * PATTERN_FLASH_SLOT_SIZE);

        /* Atomic commit: program words[1..7] first, then magic (words[0]) last */
        for (uint32_t w = 1U; w < 8U; w++) {
            if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, base_addr + (w * 4U), words[w]) != HAL_OK) {
                ok = false;
                break;
            }
        }
        if (ok) {
            if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, base_addr, words[0]) != HAL_OK) {
                ok = false;
            }
        }
    }

    HAL_FLASH_Lock();

    /* Flush ART Flash data cache so subsequent reads see newly programmed words */
    __HAL_FLASH_DATA_CACHE_DISABLE();
    __HAL_FLASH_DATA_CACHE_RESET();
    __HAL_FLASH_DATA_CACHE_ENABLE();

    if (!ok) {
        return false;
    }
    return PatternStorage_ValidateRecord(&slots[next_slot]);
}

#else

bool PatternStorage_Load(Pattern_t *out)
{
    (void)out;
    return false;
}

bool PatternStorage_Save(const Pattern_t *in)
{
    (void)in;
    return false;
}

#endif
