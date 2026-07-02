/*
 * SPDX-License-Identifier: MIT
 */
#include "tile.h"

#include "debug.h"
#include "image-loader.h"
#include "palette.h"
#include "xram.h"

#define MAX_TILE_CONFIGS (3)

#define FLAG_IN_USE _BV(0)

static image_handle_t tile_image_handle;

static uint8_t tile_flags[MAX_TILE_CONFIGS];
static int16_t tile_x[MAX_TILE_CONFIGS];
static int16_t tile_y[MAX_TILE_CONFIGS];
static xram_addr_t tile_config_xram_addr[MAX_TILE_CONFIGS];
static xram_addr_t tile_data_xram_addr[MAX_TILE_CONFIGS];

void init_tiles(void) {
    tile_image_handle = image_load("ROM:tiles", IMAGE_MODE_TILE);
    if (tile_image_handle < 0) {
        FATAL("Unable to load tiles");
        return;
    }

    if (image_get_width_pow2(tile_image_handle) !=
        image_get_height_pow2(tile_image_handle)) {
        FATAL("Tiles must be square. Got %ux%u",
              image_get_width(tile_image_handle),
              image_get_height(tile_image_handle));
        return;
    }

    uint8_t w = image_get_width(tile_image_handle);
    if (w != 8 && w != 16) {
        FATAL("Tiles must be 8x8 or 16x16. Got %ux%u",
              image_get_width(tile_image_handle),
              image_get_height(tile_image_handle));
        return;
    }
}

void update_tiles(void) {
    RIA.step0 = 1;
    for (uint8_t i = 0; i < MAX_TILE_CONFIGS; i++) {
        if ((tile_flags[i] & FLAG_IN_USE) == 0) {
            continue;
        }
        RIA.addr0 =
            tile_config_xram_addr[i] + offsetof(vga_mode2_config_t, x_pos_px);
        xram_write_16(tile_x[i]);
        xram_write_16(tile_y[i]);
    }
}

tile_handle_t tile_config_create(int width_tiles, int height_tiles,
                                 int x_pos_px, int y_pos_px, bool x_wrap,
                                 bool y_wrap) {
    tile_handle_t h = INV_TILE_HANDLE;
    for (uint8_t i = 0; i < MAX_TILE_CONFIGS; i++) {
        if ((tile_flags[i] & FLAG_IN_USE) == 0) {
            h = i;
            break;
        }
    }
    if (h == INV_TILE_HANDLE) {
        return INV_TILE_HANDLE;
    }

    uint8_t tile_bpp_pow2 = image_get_bpp_pow2(tile_image_handle);
    xram_addr_t config = xram_alloc(sizeof(vga_mode2_config_t));
    if (!config) {
        return INV_TILE_HANDLE;
    }

    xram_addr_t data = xram_alloc(width_tiles * height_tiles);
    if (!data) {
        xram_free(config);
        return INV_TILE_HANDLE;
    }

    xram_addr_t palette = xram_alloc(1 << (tile_bpp_pow2 + 1));
    if (!palette) {
        xram_free(data);
        xram_free(config);
        return INV_TILE_HANDLE;
    }

    RIA.step0 = 1;
    RIA.addr0 = config;

    xram_write_8(x_wrap);  // x_wrap
    xram_write_8(y_wrap);  // y_wrap
    xram_write_16(x_pos_px);
    xram_write_16(y_pos_px);
    xram_write_16(width_tiles);
    xram_write_16(height_tiles);
    xram_write_16(data);
    xram_write_16(image_get_default_palette_xram_addr(tile_image_handle));
    xram_write_16(image_get_xram_addr(tile_image_handle, 0));

    tile_flags[h] = FLAG_IN_USE;
    tile_x[h] = x_pos_px;
    tile_y[h] = y_pos_px;
    tile_config_xram_addr[h] = config;
    tile_data_xram_addr[h] = data;

    return h;
}

void tile_set_plane(tile_handle_t h, uint8_t plane, uint16_t first_scanline,
                    uint16_t last_scanline) {
    uint8_t tile_bpp_pow2 = image_get_bpp_pow2(tile_image_handle);
    uint16_t tile_size = (image_get_width_pow2(tile_image_handle) == 4)
                             ? VGA_MODE2_SIZE_16x16
                             : VGA_MODE2_SIZE_8x8;

    xreg_vga_mode(VGA_MODE_TILE, tile_bpp_pow2 | tile_size,
                  tile_config_xram_addr[h], plane, first_scanline,
                  last_scanline);
}

xram_addr_t tile_get_xram_addr(tile_handle_t h) {
    return tile_data_xram_addr[h];
}

