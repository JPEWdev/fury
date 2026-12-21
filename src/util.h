/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _UTIL_H
#define _UTIL_H

#include <stdbool.h>
#include <stdint.h>

#include "bcd.h"

#define POW2_1 (0)
#define POW2_2 (1)
#define POW2_4 (2)
#define POW2_8 (3)
#define POW2_16 (4)
#define POW2_32 (5)
#define POW2_64 (6)
#define POW2_128 (7)
#define POW2_256 (8)
#define POW2_512 (9)

#define ARRAY_SIZE(arr) ((sizeof(arr)) / (sizeof(arr[0])))

#define _BV(bit) (1 << (bit))
#define _BMASK(bits) ((1 << bits) - 1)

#define U16_HEX_STR_SIZE (4)
#define U16_STR_SIZE (5)
#define I16_STR_SIZE (6)

#define disable_interrupts() asm volatile("sei")
#define enable_interrupts() asm volatile("cli")
#define breakpoint() \
    asm volatile(    \
        "brk\n"      \
        ".byte 0")

#define swap(a, b)          \
    do {                    \
        typeof(a) temp = a; \
        (a) = (b);          \
        (b) = temp;         \
    } while (0)

#define min(a, b) ((a > b) ? (b) : (a))
#define max(a, b) ((a > b) ? (a) : (b))

enum direction {
    NORTH,
    SOUTH,
    EAST,
    WEST,
};

#define DIRECTION_COUNT (4)
#define foreach_direction(var) \
    for (enum direction var = NORTH; var <= WEST; var++)

uint8_t __attribute__((pure)) setbit(uint8_t bit);
uint8_t __attribute__((pure)) clrbit(uint8_t bit);

struct bb8 {
    uint8_t north;
    uint8_t south;
    uint8_t east;
    uint8_t west;
};

struct bb16 {
    int16_t north;
    int16_t south;
    int16_t east;
    int16_t west;
};

struct bb16 bb_add_offset(struct bb8 const* bb, int16_t x, int16_t y);
struct bb16 bb16_add_offset(struct bb16 const* bb, int16_t x, int16_t y);
bool bb16_intersect(struct bb16 const* a, struct bb16 const* b);

char* uint_to_string(uint16_t i, char str[U16_STR_SIZE + 1]);
char* int_to_string(int16_t i, char str[I16_STR_SIZE + 1]);
char* u16_to_string(uint16_t i, char str[U16_HEX_STR_SIZE + 1]);

uint8_t fast_strlen(char* s);
void pad_string(char* str, uint8_t size, uint8_t offset);

enum direction dir_from(uint16_t from_x, uint16_t from_y, uint16_t to_x,
                        uint16_t to_y);

uint8_t _disable_int(void);
void _restore_int(uint8_t* p);

#define DISABLE_INTERRUPTS()                                      \
    for (uint8_t _di_todo                                         \
         __attribute__((cleanup(_restore_int))) = _disable_int(); \
         _di_todo; _di_todo = 0)

#endif
