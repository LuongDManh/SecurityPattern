#include "pattern_logic.h"
#include <string.h>

void Pattern_Reset(Pattern_t *p)
{
    if (p == NULL) {
        return;
    }
    memset(p->dots, 0xFF, sizeof(p->dots));
    p->length = 0U;
}

bool Pattern_Contains(const Pattern_t *p, uint8_t dot)
{
    if (p == NULL || dot >= PATTERN_MAX_LEN) {
        return false;
    }
    for (uint8_t i = 0U; i < p->length && i < PATTERN_MAX_LEN; i++) {
        if (p->dots[i] == dot) {
            return true;
        }
    }
    return false;
}

int8_t Pattern_GetMidpoint(uint8_t from, uint8_t to)
{
    if (from >= PATTERN_MAX_LEN || to >= PATTERN_MAX_LEN || from == to) {
        return -1;
    }
    uint8_t r1 = from / 3U;
    uint8_t c1 = from % 3U;
    uint8_t r2 = to / 3U;
    uint8_t c2 = to % 3U;

    if (((r1 + r2) % 2U == 0U) && ((c1 + c2) % 2U == 0U)) {
        return (int8_t)(((r1 + r2) / 2U) * 3U + ((c1 + c2) / 2U));
    }
    return -1;
}

bool Pattern_AddDot(Pattern_t *p, uint8_t dot)
{
    if (p == NULL || dot >= PATTERN_MAX_LEN || p->length >= PATTERN_MAX_LEN) {
        return false;
    }
    if (Pattern_Contains(p, dot)) {
        return false;
    }

    if (p->length > 0U) {
        int8_t mid = Pattern_GetMidpoint(p->dots[p->length - 1U], dot);
        if (mid >= 0 && !Pattern_Contains(p, (uint8_t)mid) && p->length < PATTERN_MAX_LEN) {
            p->dots[p->length++] = (uint8_t)mid;
        }
    }

    if (p->length < PATTERN_MAX_LEN) {
        p->dots[p->length++] = dot;
        return true;
    }
    return false;
}

bool Pattern_IsValid(const Pattern_t *p)
{
    if (p == NULL || p->length < PATTERN_MIN_LEN || p->length > PATTERN_MAX_LEN) {
        return false;
    }
    uint16_t seen_mask = 0U;
    for (uint8_t i = 0U; i < p->length; i++) {
        uint8_t d = p->dots[i];
        if (d >= PATTERN_MAX_LEN) {
            return false;
        }
        uint16_t bit = (uint16_t)(1U << d);
        if ((seen_mask & bit) != 0U) {
            return false;
        }
        seen_mask |= bit;
    }
    return true;
}

bool Pattern_Equals(const Pattern_t *a, const Pattern_t *b)
{
    if (a == NULL || b == NULL) {
        return false;
    }
    if (a->length != b->length || a->length > PATTERN_MAX_LEN) {
        return false;
    }
    for (uint8_t i = 0U; i < a->length; i++) {
        if (a->dots[i] != b->dots[i]) {
            return false;
        }
    }
    return true;
}
