#ifndef PATTERN_LOGIC_H
#define PATTERN_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PATTERN_MIN_LEN 4U
#define PATTERN_MAX_LEN 9U

typedef struct {
    uint8_t dots[PATTERN_MAX_LEN];
    uint8_t length;
} Pattern_t;

void Pattern_Reset(Pattern_t *p);
bool Pattern_Contains(const Pattern_t *p, uint8_t dot);
int8_t Pattern_GetMidpoint(uint8_t from, uint8_t to);
bool Pattern_AddDot(Pattern_t *p, uint8_t dot);
bool Pattern_IsValid(const Pattern_t *p);
bool Pattern_Equals(const Pattern_t *a, const Pattern_t *b);

#ifdef __cplusplus
}
#endif

#endif /* PATTERN_LOGIC_H */
