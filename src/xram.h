/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _XRAM_H
#define _XRAM_H

#include <rp6502.h>
#include <stdint.h>

#include "ria.h"
#include "vga.h"

#define SCREEN_WIDTH_PX (320)
#define SCREEN_HEIGHT_PX (240)

#define SPRITES_PER_PLANE (16)

#define FONT_WIDTH_PX (8)
#define FONT_HEIGHT_PX (8)

struct xram {
    // psg must not cross a page boundary
    ria_psg_t psg;
    vga_mode5_sprite_t sprites[VGA_NUM_PLANES * SPRITES_PER_PLANE];
    ria_gamepad_t gamepads;
    uint8_t keyboard[32];
    uint8_t heap[1];
};

#define XRAM (*(struct xram*)0)
#define XRAM_ADDR(_name) ((uint16_t)(&(XRAM._name)))

typedef uint16_t xram_addr_t;

void xram_init_heap(void);
xram_addr_t xram_alloc_pow2(uint8_t size_pow2);
xram_addr_t xram_alloc(uint16_t size);
xram_addr_t xram_zalloc_pow2(uint8_t size_pow2);
xram_addr_t xram_zalloc(uint16_t size);
void xram_free(xram_addr_t addr);
void xram_heap_usage(uint16_t* total, uint16_t* free, uint16_t* free_blocks);

void xram_memset(xram_addr_t addr, uint8_t val, uint16_t size);
void xram_memcpy(xram_addr_t dest, xram_addr_t src, uint16_t size);
int8_t xram_memcmp(xram_addr_t a, xram_addr_t b, uint16_t size);

#define xram_write_8(_v) \
    do {                 \
        RIA.rw0 = (_v);  \
    } while (0)

#define xram_write_16(_v)             \
    do {                              \
        RIA.rw0 = (_v) & 0xFF;        \
        RIA.rw0 = ((_v) >> 8) & 0xFF; \
    } while (0)

#endif
