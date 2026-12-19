/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _MAP_H
#define _MAP_H

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>

#define MAP_HANDLE_INV (0xFF)

typedef uint8_t map_tile_attr_t;
enum {
    MAP_ATTR_NONE = 0,
    MAP_ATTR_IMPASSABLE,
    MAP_ATTR_TXT_1,
};

typedef uint8_t map_handle_t;

void map_init(void);
void map_update(void);
void map_load(map_handle_t h, char const* filename);
map_handle_t map_config_create(void);
void map_set_scanlines(map_handle_t h, uint16_t first_scanline,
                       uint16_t last_scanline);
void map_set_pos(map_handle_t h, int16_t x, int16_t y);
uint8_t map_get_height_tile(map_handle_t h);
uint8_t map_get_width_tile(map_handle_t h);
uint16_t map_get_height_px(map_handle_t h);
uint16_t map_get_width_px(map_handle_t h);
map_tile_attr_t map_get_attr(map_handle_t h, uint8_t tile_x, uint8_t tile_y);
bool map_is_passable(map_handle_t h, uint8_t tile_x, uint8_t tile_y);
int16_t screen_x_to_map_x(map_handle_t h, int16_t x);
int16_t screen_y_to_map_y(map_handle_t h, int16_t y);
int16_t map_x_to_screen_x(map_handle_t h, int16_t map_x);
int16_t map_y_to_screen_y(map_handle_t h, int16_t map_y);
uint8_t map_x_to_tile_x(map_handle_t h, int16_t map_x);
uint8_t map_y_to_tile_y(map_handle_t h, int16_t map_y);
uint8_t map_tile_dim(map_handle_t h);
int16_t map_tile_x_to_x(map_handle_t h, uint8_t tile_x);
int16_t map_tile_y_to_y(map_handle_t h, uint8_t tile_y);
int16_t map_tile_x_center(map_handle_t h, uint8_t tile_x);
int16_t map_tile_y_center(map_handle_t h, uint8_t tile_y);
void map_center(map_handle_t map, int16_t map_x, int16_t map_y);
void map_read_text(map_handle_t h, uint8_t idx, char* buf, size_t len);
bool map_get_tile_text(map_handle_t h, uint8_t tile_x, uint8_t tile_y,
                       char* buf, size_t len);

#endif

