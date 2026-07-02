/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _CHAR_H
#define _CHAR_H

#include <stdint.h>

#define INV_CHAR_HANDLE (0xFF)

typedef uint8_t char_handle_t;
typedef uint16_t xram_addr_t;

enum char_bpp {
    CHAR_BPP_1 = 0,
    CHAR_BPP_4_REVERSE,
    CHAR_BPP_4,
    CHAR_BPP_8,
    CHAR_BPP_16,
};

void init_font(void);

char_handle_t char_config_create(enum char_bpp char_bpp, int width_chars,
                                 int height_chars, int x_pos_px, int y_pos_px,
                                 xram_addr_t palette);

void char_set_plane(char_handle_t h, uint8_t plane, uint16_t first_scanline,
                    uint16_t last_scanline);

void char_write(char_handle_t h, uint16_t offset, char const* s, uint8_t fg,
                uint8_t bg);

void char_put(char_handle_t h, uint16_t offset, char c, uint8_t fg, uint8_t bg);

void char_fill(char_handle_t h, uint16_t offset, uint16_t len, char c,
               uint8_t fg, uint8_t bg);

uint8_t char_get_width_chars(char_handle_t h);
uint8_t char_get_height_chars(char_handle_t h);
uint16_t char_get_length(char_handle_t h);

#endif

