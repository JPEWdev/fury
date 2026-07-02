/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _VGA_H
#define _VGA_H

#define VGA_NUM_PLANES (3)

#define VGA_CANVAS_80_COL (0)
#define VGA_CANVAS_320x240 (1)
#define VGA_CANVAS_320x180 (2)
#define VGA_CANVAS_640x480 (3)
#define VGA_CANVAS_640x360 (4)

#define VGA_MODE_CONSOLE (0)
#define VGA_MODE_CHARACTER (1)
#define VGA_MODE_TILE (2)
#define VGA_MODE_BITMAP (3)
#define VGA_MODE_SPRITE16 (4)
#define VGA_MODE_SPRITE (5)

#define VGA_MODE1_SIZE_8x8 (0)
#define VGA_MODE1_SIZE_8x16 _BV(3)

#define VGA_MODE2_SIZE_8x8 (0)
#define VGA_MODE2_SIZE_16x16 _BV(3)

#define VGA_MODE5_OPT_1_BIT_COLOR (0)
#define VGA_MODE5_OPT_2_BIT_COLOR (1)
#define VGA_MODE5_OPT_4_BIT_COLOR (2)
#define VGA_MODE5_OPT_8_BIT_COLOR (3)

#define VGA_MODE5_OPT_SIZE_8x8 (0)
#define VGA_MODE5_OPT_SIZE_16x16 (1 << 3)
#define VGA_MODE5_OPT_SIZE_32x32 (2 << 3)
#define VGA_MODE5_OPT_SIZE_64x64 (3 << 3)
#define VGA_MODE5_OPT_SIZE_128x128 (4 << 3)
#define VGA_MODE5_OPT_SIZE_256x256 (5 << 3)
#define VGA_MODE5_OPT_SIZE_512x512 (6 << 3)

#define COLOR_FROM_RGB8(r, g, b) (((b >> 3) << 11) | ((g >> 3) << 6) | (r >> 3))
#define COLOR_FROM_RGB5(r, g, b) ((b << 11) | (g << 6) | (r))
#define COLOR_ALPHA_MASK (1u << 5)

typedef struct {
    uint16_t color;
} vga_palette_16[16];

#endif
