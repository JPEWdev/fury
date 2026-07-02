/*
 * SPDX-License-Identifier: MIT
 */
#include "char.h"

#include "debug.h"
#include "image-loader.h"
#include "xram.h"

#define MAX_CHAR_CONFIGS (4)

#define FLAG_IN_USE _BV(7)
#define FLAG_REVERSE _BV(6)
#define FLAG_BPP_MASK _BMASK(3)

static image_handle_t font_handle;

static uint8_t flags[MAX_CHAR_CONFIGS];
static uint8_t char_width[MAX_CHAR_CONFIGS];
static uint8_t char_height[MAX_CHAR_CONFIGS];
static uint16_t char_maxlen[MAX_CHAR_CONFIGS];
static xram_addr_t data_xram_addr[MAX_CHAR_CONFIGS];
static xram_addr_t config_xram_addr[MAX_CHAR_CONFIGS];

void init_font(void) {
    font_handle = image_load("ROM:font", IMAGE_MODE_FONT);
    if (font_handle < 0) {
        FATAL("Unable to load font");
    }
}

char_handle_t char_config_create(enum char_bpp char_bpp, int width_chars,
                                 int height_chars, int x_pos_px, int y_pos_px,
                                 xram_addr_t palette) {
    char_handle_t h = INV_CHAR_HANDLE;

    for (uint8_t i = 0; i < MAX_CHAR_CONFIGS; i++) {
        if ((flags[i] & FLAG_IN_USE) == 0) {
            h = i;
            break;
        }
    }
    if (h == INV_CHAR_HANDLE) {
        return INV_CHAR_HANDLE;
    }

    uint8_t actual_bpp_pow2 = (char_bpp == CHAR_BPP_4_REVERSE) ? 2 : char_bpp;
    uint16_t num_chars = width_chars * height_chars;

    xram_addr_t config = xram_alloc(sizeof(vga_mode1_config_t));
    if (!config) {
        return INV_CHAR_HANDLE;
    }
    xram_addr_t data = 0;
    switch (actual_bpp_pow2) {
        case 0:
            data = xram_zalloc(num_chars);
            break;
        case 2:
            data = xram_zalloc(num_chars * 2);
            break;
        case 3:
            data = xram_zalloc(num_chars * 3);
            break;
        case 4:
            data = xram_zalloc(num_chars * 6);
            break;
    }
    if (!data) {
        xram_free(config);
        return INV_CHAR_HANDLE;
    }

    RIA.step0 = 1;
    RIA.addr0 = config;
    xram_write_8(0);  // x_wrap
    xram_write_8(0);  // y_wrap
    xram_write_16(x_pos_px);
    xram_write_16(y_pos_px);
    xram_write_16(width_chars);
    xram_write_16(height_chars);
    xram_write_16(data);
    xram_write_16(palette);
    xram_write_16(image_get_xram_addr(font_handle, 0));

    flags[h] = FLAG_IN_USE | char_bpp;
    char_width[h] = width_chars;
    char_height[h] = height_chars;
    char_maxlen[h] = width_chars * height_chars;
    data_xram_addr[h] = data;
    config_xram_addr[h] = config;

    return h;
}

void char_set_plane(char_handle_t h, uint8_t plane, uint16_t first_scanline,
                    uint16_t last_scanline) {
    uint8_t font_size = (image_get_height_pow2(font_handle) == 4)
                            ? VGA_MODE1_SIZE_8x16
                            : VGA_MODE1_SIZE_8x8;

    xreg_vga_mode(VGA_MODE_CHARACTER, (flags[h] & FLAG_BPP_MASK) | font_size,
                  config_xram_addr[h], plane, first_scanline, last_scanline);
}

static void write_1bpp(char_handle_t h, uint16_t offset, char const* s) {
    RIA.step0 = 1;
    RIA.addr0 = data_xram_addr[h] + offset;
    for (char const* c = s; *c && offset < char_maxlen[h]; c++, offset++) {
        RIA.rw0 = *c;
    }
}

static void write_4bpp(char_handle_t h, uint16_t offset, char const* s,
                       uint8_t fg, uint8_t bg) {
    RIA.step0 = 1;
    RIA.addr0 = data_xram_addr[h] + offset * 2;
    for (char const* c = s; *c && offset < char_maxlen[h]; c++, offset++) {
        RIA.rw0 = *c;
        RIA.rw0 = (bg << 4) | fg;
    }
}

static void write_8bpp(char_handle_t h, uint16_t offset, char const* s,
                       uint8_t fg, uint8_t bg) {
    RIA.step0 = 1;
    RIA.addr0 = data_xram_addr[h] + offset * 3;
    for (char const* c = s; *c && offset < char_maxlen[h]; c++, offset++) {
        RIA.rw0 = *c;
        RIA.rw0 = fg;
        RIA.rw0 = bg;
    }
}

void char_write(char_handle_t h, uint16_t offset, char const* s, uint8_t fg,
                uint8_t bg) {
    switch (flags[h] & FLAG_BPP_MASK) {
        case CHAR_BPP_1:
            write_1bpp(h, offset, s);
            break;
        case CHAR_BPP_4_REVERSE:
            write_4bpp(h, offset, s, bg, fg);
            break;
        case CHAR_BPP_4:
            write_4bpp(h, offset, s, fg, bg);
            break;
        case CHAR_BPP_8:
            write_8bpp(h, offset, s, fg, bg);
            break;
    }
}

void char_put(char_handle_t h, uint16_t offset, char c, uint8_t fg,
              uint8_t bg) {
    char buf[2] = {c, 0};

    char_write(h, offset, buf, fg, bg);
}

void char_fill(char_handle_t h, uint16_t offset, uint16_t len, char c,
               uint8_t fg, uint8_t bg) {
    char buf[2] = {c, 0};
    for (uint16_t i = 0; i < len; i++) {
        char_write(h, offset + i, buf, fg, bg);
    }
}

uint8_t char_get_width_chars(char_handle_t h) { return char_width[h]; }

uint8_t char_get_height_chars(char_handle_t h) { return char_height[h]; }

uint16_t char_get_length(char_handle_t h) { return char_maxlen[h]; }

