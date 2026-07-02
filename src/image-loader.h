/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _IMAGE_LOADER_H
#define _IMAGE_LOADER_H

#include <stdint.h>

typedef int8_t image_handle_t;
typedef uint8_t palette_handle_t;
typedef uint16_t xram_addr_t;

enum image_mode {
    IMAGE_MODE_SPRITE,
    IMAGE_MODE_FONT,
    IMAGE_MODE_TILE,
};

image_handle_t image_load(char const* name, enum image_mode mode);
void image_ref(image_handle_t idx);
void image_unref(image_handle_t idx);
void image_mem_usage(uint16_t* total, uint16_t* free);

uint8_t image_get_width_pow2(image_handle_t idx);
uint8_t image_get_height_pow2(image_handle_t idx);
uint8_t image_get_width(image_handle_t idx);
uint8_t image_get_height(image_handle_t idx);
uint8_t image_get_num_frames(image_handle_t idx);
uint8_t image_get_bpp_pow2(image_handle_t idx);
uint16_t image_get_xram_addr(image_handle_t idx, uint8_t frame);
palette_handle_t image_get_default_palette(image_handle_t idx);
xram_addr_t image_get_default_palette_xram_addr(image_handle_t idx);

#endif
