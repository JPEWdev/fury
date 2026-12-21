/*
 * SPDX-License-Identifier: MIT
 */

#include "util.h"

#include <string.h>

// #include "reg.h"

#define setbit_helper(b) \
    case b:              \
        return 1 << b

uint8_t setbit(uint8_t bit) {
    switch (bit) {
        setbit_helper(0);
        setbit_helper(1);
        setbit_helper(2);
        setbit_helper(3);
        setbit_helper(4);
        setbit_helper(5);
        setbit_helper(6);
        setbit_helper(7);
    }
    return 0;
}

#define clrbit_helper(b) \
    case b:              \
        return (uint8_t)(~(1 << b))

uint8_t clrbit(uint8_t bit) {
    switch (bit) {
        clrbit_helper(0);
        clrbit_helper(1);
        clrbit_helper(2);
        clrbit_helper(3);
        clrbit_helper(4);
        clrbit_helper(5);
        clrbit_helper(6);
        clrbit_helper(7);
    }
    return 0xFF;
}

struct bb16 bb_add_offset(struct bb8 const* bb, int16_t x, int16_t y) {
    struct bb16 result;
    result.north = y + bb->north;
    result.south = y + bb->south;
    result.east = x + bb->east;
    result.west = x + bb->west;
    return result;
}

struct bb16 bb16_add_offset(struct bb16 const* bb, int16_t x, int16_t y) {
    struct bb16 result;
    result.north = y + bb->north;
    result.south = y + bb->south;
    result.east = x + bb->east;
    result.west = x + bb->west;
    return result;
}

bool bb16_intersect(struct bb16 const* a, struct bb16 const* b) {
    return (a->north <= b->south) && (b->north <= a->south) &&
           (a->west <= b->east) && (b->west <= a->east);
}

char* uint_to_string(uint16_t i, char str[U16_STR_SIZE + 1]) {
    if (i == 0) {
        str[0] = '0';
        str[1] = '\0';
        return &str[1];
    }

    char* c = str;
    while (i) {
        *c = '0' + (i % 10);
        i = i / 10;
        c++;
    }

    *c = '\0';
    char* ret = c;

    // Reverse string
    char* s = str;
    c--;
    for (; c > s; c--, s++) {
        *c ^= *s;
        *s ^= *c;
        *c ^= *s;
    }

    return ret;
}

char* int_to_string(int16_t i, char str[I16_STR_SIZE + 1]) {
    if (i == 0) {
        str[0] = '0';
        str[1] = '\0';
        return &str[1];
    }

    if (i < 0) {
        i = -i;
        str[0] = '-';
        return uint_to_string(i, &str[1]);
    }
    return uint_to_string(i, str);
}

static char get_hex_char(uint8_t n) {
    char result;
    // A neat trick is that adding '0' to the nibble in BCD mode will correctly
    // choose the correct hex character, since the overflow when >= 10 will
    // place the index into the upper case numbers
    __attribute__((leaf)) asm(
        "sed\n"
        "cmp #10\n"
        "adc #%2\n"
        "cld\n" :
        // Output
        "+a"(result) :
        // Input
        "a"(n),
        "i"('0') :
        // Clobbers
        "c", "v");
    return result;
}

// Converts a uint16_t to a hexadecimal string. The uint16_t can be either
// binary, or BCD
char* u16_to_string(uint16_t v, char str[U16_HEX_STR_SIZE + 1]) {
    uint8_t num_chars = 1;
    if (v & 0xF000) {
        num_chars = 4;
    } else if (v & 0x0F00) {
        num_chars = 3;
    } else if (v & 0x00F0) {
        num_chars = 2;
    }
    str[num_chars] = '\0';
    for (uint8_t i = 1; i <= num_chars; i++) {
        str[num_chars - i] = get_hex_char(v & 0xF);
        v = v >> 4;
    }
    return &str[num_chars];
}

uint8_t fast_strlen(char* s) {
    uint8_t i;
    for (i = 0; s[i]; i++);
    return i;
}

void pad_string(char* str, uint8_t size, uint8_t offset) {
    for (uint8_t i = offset; i < size - 1; i++) {
        str[i] = ' ';
    }

    str[size - 1] = '\0';
}

enum direction dir_from(uint16_t from_x, uint16_t from_y, uint16_t to_x,
                        uint16_t to_y) {
    int8_t delta_x = from_x - to_x;
    int8_t delta_y = from_y - to_y;

    if (delta_x >= 0) {
        if (delta_y >= 0) {
            if (delta_x > delta_y) {
                return WEST;
            } else {
                return NORTH;
            }
        } else {
            if (delta_x > -delta_y) {
                return WEST;
            } else {
                return SOUTH;
            }
        }
    } else {
        if (delta_y >= 0) {
            if (-delta_x > delta_y) {
                return EAST;
            } else {
                return NORTH;
            }
        } else {
            if (-delta_x > -delta_y) {
                return EAST;
            } else {
                return SOUTH;
            }
        }
    }
}

uint8_t _disable_int(void) {
    disable_interrupts();
    return 1;
}

void _restore_int(uint8_t* p) { enable_interrupts(); }
