/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _TILE_H
#define _TILE_H

#include <stdint.h>
#include <stdbool.h>

#define INV_TILE_HANDLE (0xFF)

typedef uint8_t tile_handle_t;
typedef uint16_t xram_addr_t;

void init_tiles(void);

void update_tiles(void);

tile_handle_t tile_config_create(int width_tiles, int height_tiles,
                                 int x_pos_px, int y_pos_px, bool x_wrap,
                                 bool y_wrap);

void tile_set_plane(tile_handle_t h, uint8_t plane, uint16_t first_scanline,
                    uint16_t last_scanline);

xram_addr_t tile_get_xram_addr(tile_handle_t h);

#endif
